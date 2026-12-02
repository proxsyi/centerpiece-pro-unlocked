# Round 3 findings

Scope: Goal A (14 newly available NXP driver directories) and Goal B (weak Zephyr candidates from round 2, plus a
sweep of the rest of the kernel cluster). Tools are in `report/tools_v3/` and reuse the v1 scorer, the v1-tuned
HIGH/CAND rule (unchanged) and the v2 Zephyr/ThreadX references. Proposed renames: `report/RENAMES_ROUND3.csv`.
`firmware_src/MANIFEST.csv` was **not** edited.

Every "confirmed" below was read by hand against the firmware's decompiled C, the raw binary (literal-pool values),
and the reference source/headers. The tool score was used only to find candidates.

## Setup notes (things that differ from what the task assumed)

* `report/work` and `report/work2` (round 1/2 caches) did not exist, so both were rebuilt first (`tools_v1/pipeline.py
  --rebuild` + `analyze.py`, then `tools_v2/genoffsets.sh` + `run2.py --rebuild`). Rebuilt numbers match round 2's
  reported shape (v1: 78 HIGH / 154 CAND; v1+v2: 98 HIGH / 196 CAND).
* The v1 tuning never reached a zero-false-positive setting (0 of 25920 combinations). Cross-optimisation false positives
  were already 3 (v1) / 4 (v1+v2). With the round-3 references they are 8 (see "What the new references changed").

## Goal A: new NXP drivers

### What could and could not be compiled

33 source units across the 14 directories x 4 optimisation levels (132 compiles); **16 units (64 compiles) build**.
Full log: `report/work3/build_log.json`.

| Directory | Result |
|---|---|
| `lpc_crc`, `lpc_dma`, `mrt`, `utick`, `wwdt`, `trng`, `lpc_rtc`, `powerquad` (6 of 7 files) | built as-is |
| `casper` | built after adding a one-line `math.h` shim (`double ceil(double);`) |
| `lpc_i2c` | built after `-DI2C_RSTS_N=FLEXCOMM_RSTS -DI2C_CLOCKS=FLEXCOMM_CLOCKS` (my substitution; only affects init tables) |
| `powerquad/fsl_powerquad_cmsis.c` | **not built**: needs CMSIS-DSP `arm_math.h`, absent from `refs/` |
| `lpc_minispi`, `lpc_miniusart`, `lpc_rit`, `lpflexcomm` (all files) | **not built, deliberately**: they target other SoCs (LPC51U68/LPC5410x register layouts, MCX LP* peripherals). `refs/mcux-sdk/devices/` only holds LPC55S69 headers (plus K32L3A60 cmake stubs), so compiling them against LPC55S69 would produce code no real chip ran. The matching device headers are absent from `refs/`; not fetched per the rules. |

### Result: one real match, the LPC DMA driver (`lpc_dma/fsl_dma.c`)

Sixteen firmware functions, listed with evidence in `RENAMES_ROUND3.csv`. Hard evidence from the binary, independent of the
scorer (these are literal values read out of the firmware image and compared with the LPC55S69 headers):

* DMA0 base `0x40082000` and `+0x25000` = `DMA1_BASE_NS` `0x400A7000` (`DMA_GetInstance`, 0x10060)
* clock-gate table `{0x0014, 0x0201}` = `kCLOCK_Dma0` (AHBCLKCTRL0 bit 20), `kCLOCK_Dma1` (AHBCLKCTRL2 bit 1); reset table
  `{0x14, 0x20001}`; IRQ table `{1, 58}` (DMA0_IRQn, DMA1_IRQn); descriptor tables two 0x200 blocks apart
* `DMA_SubmitChannelTransfer` returns the constant `5000`; `kStatus_DMA_Busy = MAKE_STATUS(kStatusGroup_DMA = 50, 0)`
* `DMA_IRQHandle` loops 23 channels (`FSL_FEATURE_DMA_NUMBER_OF_CHANNELSn(DMA0)`) and passes callbacks
  `(true, IntA=0)`, `(true, IntB=1)`, `(false, IntError=2)`
* the run `0x1aaec -> 0x1ab50 -> 0x1ab56 -> 0x1ab86 -> 0x1aba6` is byte-for-byte contiguous (100+6+48+32) in `fsl_dma.c` source
  order (Abort, SetCallback, SetChannelConfig, PrepareChannelTransfer, StartTransfer)

Corrections to the tool's own picks:

* `0xd9e8`: tool HIGH said `DMA_CreateDescriptor` (Dice 0.58). It is **not**: it writes no descriptor. It is the header's
  `static inline DMA_SetChannelXferConfig`, emitted out of line as a `.constprop` clone (6 of 8 parameters; clrTrig/intB
  folded to 0). The reference build cannot produce that name because header inlines are not emitted from the `.c` units.
* `0x10384`: tool top-1 `DMA_LoadChannelDescriptor` (0.42). Rejected: it programs a register block at `0x40004000` (PINT in
  the LPC55S69 header) via bit-mask/enable logic, not DMA descriptors.
* `0x168ec`, `0x17486`, `0x174e2` (14 bytes, Dice 0.80 vs `DMA_SubmitChannelDescriptor`): rejected, each is
  `FUN_00009b30(); return arg;` with no DMA content.
* `0x1ab50` `DMA_SetCallback` (6 bytes, Dice 1.00) is a generic two-store setter. I list it as `B-positional`: its identity
  rests only on exact contiguity between two hand-verified neighbours. Drop it if you want only content-verified names.

SDK revision note: the firmware read-modify-writes the write-1-to-set/clear registers (`ENABLESET |= bit`, `ABORT |= bit`,
`INTENSET |= bit`) where `refs/` uses a plain store (`DMA_COMMON_REG_SET`). That is consistent in every function, lowers their
Dice (e.g. 0.59 for `DMA_CreateHandle`), and points to an older SDK than the one in `refs/`. I cannot confirm the older
source offline; it does not affect any attribution.

### Result: the other new drivers are not in the firmware

Test: scan the firmware image for each peripheral's base address (secure `0x5...` and non-secure `0x4...` alias), 2-byte
stride so misaligned literals are not missed (this can only over-report).

| Peripheral | Literal references to its base |
|---|---|
| CRC engine, WWDT, MRT0, RTC, RNG/TRNG, CASPER, POWERQUAD | **0** |
| UTICK0 | 1, which is a straddle artifact: at `0x614c` the adjacent literals `0xe000e100` and `0x40085000` overlap as `0x5000e000`. Real count 0 |
| DMA0 | 4 (includes `DMA_GetInstance`); DMA1 = 0, consistent with the computed `+0x25000` |

So the scorer hits for these libraries (`CRC_Reset` 0.86, `WWDT_Deinit` 0.86, `UTICK_*` 0.57, `RTC_*` 0.3-0.7,
`casper` 0.3-0.7, `PQ_*` 0.3-0.5, all margin < 0.14 and mostly < 10 instructions) are shape coincidences, not matches. The same
holds for `lpc_i2c` (`I2C_MasterTransferBlocking` 0.33-0.43; IRQ-handler stubs 0.57-0.74): the firmware's I2C-looking code is
better explained by the already-compiled `flexcomm/i2c`, and `lpc_i2c` is a near-twin of it (1280-line diff, same API).
No rename proposed for any of these.

Limit of the base-address test: a peripheral addressed purely by computed offsets from another base would not show. Nothing
in the code I read suggests that for these blocks.

### What the new references changed (regression check, `tools_v3/regress3.py`)

* Labeled positives: 28 -> 27 correct-HIGH. The one change: `SCTIMER_GetDefaultConfig` (0x1ac36) stays correct top-1 but
  drops HIGH -> CAND (margin 0.03) because a new default-config function is a near twin.
* Cross-optimisation false positives 4 -> 8. The new ones are sibling pairs *within* the new libraries
  (`DMA_LoadChannelDescriptor`<->`DMA_SubmitChannelDescriptor`, `CRC_Reset`->`CRC_Init`,
  `I2C_MasterTransferAbort`->`I2C_MasterTransferAbortDMA`). Takeaway: for short functions in these libraries, tool HIGH is not
  sufficient. That is why every DMA name above was verified by hand.
* Tool HIGH on unnamed functions: 98 -> 109 (all of the delta is DMA plus the Goal B items).

## Goal B: weak Zephyr leads

Important context: the firmware's Zephyr is **older** than `refs/zephyr` (`4.5.99`). Evidence: `z_arm_svc` arg count (round 2),
`thread_state` at `+0xd` vs `+0x10` in refs, `k_mutex.owner_orig_prio` at `+0x10` (refs: `held_node`), `z_pend_curr` without the
ISR `k_panic` guard, `_kernel.ready_q` 4 bytes later than the refs probe. Version drift, not a different kernel, but it explains
the low Dice values. Reference struct offsets below come from a probe compile (`tools_v3/offsetprobe.c`, round-2 Zephyr flags).

| Address | Lead | Verdict | Why |
|---|---|---|---|
| `0x13c48` | `z_setup_new_thread` (0.53) | **CONFIRM** | See below. |
| `0x13e74` | `z_impl_k_msgq_get` (0.63) | **CONFIRM** | See below. |
| `0x13f28` | `z_impl_k_mutex_lock` (0.52) | **CONFIRM, with caveat** | See below. |
| `0x143d8` | `z_sched_lock_reschedule` (0.69) | **Lead's name REJECTED; function is `update_cache`** | See below. |
| `0x14d70` | `z_impl_k_timer_start` (0.55) | **CONFIRM, with caveat** | See below. |
| `0x1da4c` | `register_events` | skipped as instructed | |

### 0x13c48 `z_setup_new_thread` — confirm
* Callers settle it. `0x13a54` is the idle-thread creation: stack `0x140 * n`, size `0x140`, prio `0xf`, options `1` (`K_ESSENTIAL`),
  then clears bit `0x04` of `thread+0xd` (`&= 0xfb`). The call at line 1471 of `module_00012000_00013fff.c` is the main-thread
  creation: thread object `0x20005110`, stack `0x2000e058`, size `0x800`, entry `LAB_00013a08` (the main-thread entry), prio 1,
  options 1, a name pointer, followed by the same `&= 0xfb` on `0x2000511d` and `z_ready_thread(0x20005110)` (`0x1d64a`).
  Ten arguments (the decompiler dropped the stack one): `(thread, stack, size, entry, p1, p2, p3, prio, options, name)`.
* Body vs `kernel/thread.c:869`: `join_queue` self-linked (+0x58/+0x5c; `z_waitq_init`); base init `+8=0, +0xc=options, +0xd=4,
  +0xe=prio, +0xf=0` (value 4 = `_THREAD_SLEEPING` in refs / `PRESTART` older; same bit); timeout node zeroed at +0x18/+0x1c
  (`base.timeout` = +0x18 in the probe); stack rounded to 8, TLS helper `0xbb80`, `stack_info {+0x74 start, +0x78 size, +0x7c delta}`
  (probe: `stack_info` to `resource_pool` spacing is 0xc in both); `arch_new_thread` called with 7 args in the same order (already named);
  `init_data` (+0x54) = NULL (probe: 0x54); `resource_pool` = `_current ? _current->resource_pool : NULL` (the `init_thread_from_parent` guard); returns `stack_ptr`.
* Not explained: a one-byte zero store at `+0x70`. Nothing in `refs/` writes there (`no_wake_on_timeout`, which I would expect,
  does not exist in this tree). Not contradictory; stated as unverified.
* Offsets that differ from the probe (+0xd state, +0x74 vs +0x90 stack_info) are configuration/version drift, uniform across callers.

### 0x13e74 `z_impl_k_msgq_get` — confirm
* All six `k_msgq` fields match the probe exactly: `+8 msg_size, +0x10 buffer_start, +0x14 buffer_end, +0x18 read_ptr, +0x1c write_ptr,
  +0x20 used_msgs`. The passed lock `param_1+8` is `&msgq->lock` (a zero-size spinlock sharing `msg_size`'s address), same as in the
  already-confirmed `z_impl_k_msgq_put`.
* Control flow: used>0: memcpy out, advance `read_ptr` with wrap to `buffer_start`, `used--`; `z_unpend_first_thread` (0x1d714); if a sender
  waits: memcpy `pending->swap_data` (+0x14) into `write_ptr`, advance/wrap, `used++`, `arch_thread_return_value_set(+0x8c, 0)`,
  `z_ready_thread`, `reschedule`. used==0: `K_NO_WAIT` -> `-ENOMSG` (0xffffffdd = -35); else `current->swap_data = data` then `z_pend_curr`.
* Order of memcpy vs pointer advance differs from refs (equivalent semantics). Tool Dice is low only for that and the unpend inlining.

### 0x13f28 `z_impl_k_mutex_lock` — confirm, with caveat
* `k_mutex` offsets `wait_q +0, owner +8, lock_count +0xc` match the probe. `+0x10` is used as a signed priority (owner_orig_prio) where
  `refs/zephyr` has `held_node`. The firmware therefore implements the **pre-held_mutexes design**; the comparison against refs source
  is partial. Matching parts: `lock_count==0 || owner==_current` fast path; `K_NO_WAIT` -> `-EBUSY` (0xfffffff0); `new_prio_for_inheritance`
  (min of the two priorities floored at -0x7f); `adjust_owner_prio` -> priority-set helper `0x1d3e4`; `z_pend_curr`; timeout path re-locks and
  recomputes owner priority; `-EAGAIN` (0xfffffff5); callers pass `K_FOREVER` as two `0xffffffff` words.
* Differs from refs: no chain walk / deadlock detect, and the timeout tail uses `owner_orig_prio` plus the first waiter, not
  `held_mutexes_highest_waiter_prio`. I could not compare to the older Zephyr source offline. The identification (a `k_mutex_lock`) is
  not in doubt; the exact upstream revision is.

### 0x143d8 — `update_cache`, not `z_sched_lock_reschedule`
* Refs: `z_sched_lock_reschedule(key)` is `update_cache(0); reschedule_locked(key)`. The firmware function takes one flag and never
  reschedules. It is `update_cache(int preempt_ok)` (`sched.c:76`), out of line.
* Branch-by-branch: runq head at `+0x1c` (empty -> idle thread `+0xc`); `should_preempt`: `preempt_ok` || state `& 0x1f`
  (`DUMMY|PENDING|SLEEPING|DEAD|SUSPENDED`, constants checked in `kernel_structs.h`) || timeout node (+0x18) active (`SWAP_NONATOMIC`) ||
  `preempt < 0x80` (`_PREEMPT_THRESHOLD`); slice reset (`0x14388`) only if `next != current`; `ready_q.cache` = next or current. Callers pass
  `1` (yield/move-to-end), `0` (ready_thread, 0x14488) and `thread == _current` (priority set), the real call patterns.

### 0x14d70 `z_impl_k_timer_start` — confirm, with caveat
* 64-bit `duration` in r2:r3 and `period` on the stack (EABI), `K_FOREVER` early return, abort of the timer's timeout (`0x1d878`, same function
  `z_unpend_first_thread` uses), `period` at `+0x28` and `status = 0` at `+0x30` (both equal the probe), then `z_add_timeout(&timer->timeout,
  handler, duration)` via `0x14a98`, the same function `z_impl_k_thread_create` uses for `thread+0x18`.
* Refs differ (new `timer_lock`, `timer_arm`, observer hook; no tick adjustment). The firmware additionally clamps a relative duration to
  `max(ticks-1, 0)`; I recall that from older Zephyr but it is not verifiable from `refs/`. The identification rests on the layout and call
  structure above, not on that clamp.

## Sweep for other unmatched Zephyr functions

Unnamed functions whose best reference is Zephyr and that reached CAND/HIGH or Dice >= 0.45: **162** (`tools_v3/zscan3.py`). Honest read:

* Only the five Goal B functions reach tool HIGH (and one of them, `0x14d70`, is CAND in this run). Everything else is CAND with margin < 0.18,
  typically < 30 instructions.
* In this cluster the scorer's top-1 is often wrong where call roles are unambiguous. Example: `0x145b0` is ranked `z_fatal_error` (0.54) but is
  `z_pend_curr`. So no new tool-only renames are proposed from the 162.
* Hand-reading the helpers that the confirmed functions call produced six more names (all in `RENAMES_ROUND3.csv`):
  `0x14488 ready_thread`, `0x14520 pend_locked`, `0x145b0 z_pend_curr`, `0x14678 reschedule`, `0x1d714 z_unpend_first_thread`,
  `0x1d64a z_ready_thread`. `0x145b0`, `0x14678`, `0x1d714` are fully content-verified (tier A). `0x14488`, `0x14520` are content-read and
  corroborated by callers (tier B); `0x1d64a` is a thin wrapper identified by body + callers (tier B).
* Role-inferred leads **not** verified (listed so they are not lost): `0x14a98 z_add_timeout`, `0x1d878 z_abort_timeout`, `0x1d5d4
  unpend_thread_no_timeout`, `0x1d3e4` thread-priority-set helper, `0xbf0c` `z_swap`-family, `0x14388` time-slice reset.
* Two older HIGH results are still unapplied in the manifest and were **not** re-verified here: `0x1a6e0` `CLOCK_SetClkDiv` (Dice 1.00)
  and `0x1aef2` `USART_Enable9bitMode` (1.00).
* There may be more Zephyr functions below tool resolution; I could not find them with this scorer and did not guess.

## Caveats

* I did not apply renames anywhere. The CSV is a proposal; `B-positional` and `A-caveat` rows are the ones you may want to hold back.
* Zephyr comparisons in the 0x13xxx-0x14xxx cluster are partly against a *newer* tree than the firmware ran; where that mattered it is stated.
* Tooling edits to existing code: none. New files only (`tools_v3/`, `work3/`, `RENAMES_ROUND3.csv`, two reports). Rebuilt caches
  `report/work`, `report/work2` are regenerated artifacts.
