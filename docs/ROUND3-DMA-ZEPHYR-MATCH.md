# Round 3: LPC DMA driver (16 functions) + 10 more Zephyr kernel functions

**Scope:** static analysis only, no device access. Third automated signature-matching round
(sandboxed Claude Code subprocess, same no-device/no-new-clone/no-overriding-confirmed-matches
rules as rounds 1-2), targeting newly-fetched NXP driver directories
(`lpc_crc`, `lpc_dma`, `mrt`, `utick`, `wwdt`, `trng`, `casper`, `powerquad`, `lpc_i2c`,
`lpc_minispi`, `lpc_miniusart`, `lpc_rit`, `lpc_rtc`, `lpflexcomm`) and the weak Zephyr candidates
round 2 left unresolved. Full transcript and evidence:
`research/zephyr-rtos-match-20261202/` sibling directory is round 2's; round 3's raw outputs
(`FINDINGS_ROUND3.md`, `SUMMARY_ROUND3.md`, `RENAMES_ROUND3.csv`) are archived at
`research/round3-dma-zephyr-20261202/`. Everything applied below was spot-checked against the
firmware's own decompiled C by this session before accepting (not blind-applied from the
sandbox's output); two functions, `0xc09c`-adjacent `z_setup_new_thread` and the DMA bit-packing
helper `DMA_SetChannelXferConfig`, were independently re-derived by hand here.

## Which new driver directories are actually present in this firmware

Only **LPC DMA** (`lpc_dma/fsl_dma.c`) — confirmed by literal values read directly out of the
firmware image, independent of any scorer: DMA0 base `0x40082000`, DMA1 at `+0x25000`
(`0x400A7000` = `DMA1_BASE_NS`), clock-gate table `{0x0014, 0x0201}` matching
`kCLOCK_Dma0`/`kCLOCK_Dma1`, IRQ table `{1, 58}` matching `DMA0_IRQn`/`DMA1_IRQn`, and
`DMA_SubmitChannelTransfer` returning the constant `5000` = `kStatus_DMA_Busy`
(`MAKE_STATUS(50, 0)`). **CRC, WWDT, MRT0, RTC, RNG/TRNG, CASPER, and POWERQUAD have zero literal
references to their peripheral base addresses anywhere in the firmware image** (checked both
secure and non-secure alias ranges, 2-byte stride) — they are not present in this firmware, not
merely unmatched. `lpc_i2c`/`lpc_minispi`/`lpc_miniusart`/`lpc_rit`/`lpflexcomm` target other SoCs
entirely (their register layouts don't apply to LPC55S69) and were correctly left unbuilt rather
than compiled against the wrong headers.

## 16 DMA functions applied

`DMA_GetInstance`, `DMA_Init`, `DMA_Deinit`, `DMA_CreateHandle`,
`DMA_SubmitChannelTransferParameter`, `DMA_SubmitChannelTransfer`, `DMA_IRQHandle`,
`DMA_GetRemainingBytes`, `DMA_SetupDescriptor`, `DMA_SetupChannelDescriptor`,
`DMA_AbortTransfer`, `DMA_SetChannelConfig`, `DMA_PrepareChannelTransfer`, `DMA_StartTransfer`,
`DMA_SetChannelXferConfig` (corrects the automated tool's own top-1 pick of
`DMA_CreateDescriptor` — this is actually `fsl_dma.h`'s header-inline static function, emitted
out-of-line as a `.constprop` clone with 6 of 8 parameters; the header inline can never be
produced by compiling the reference `.c` file alone, which is why the scorer got it wrong).
**Held back, not applied:** `DMA_SetCallback` (`0x1ab50`) — its identity rests only on exact
byte-offset contiguity with its two hand-verified neighbors (a 6-byte two-store setter with no
distinguishing content of its own); listed as a lead, not a confirmed match.

## 10 more Zephyr kernel functions applied

Resolves all 5 of round 2's deliberately-left-unresolved weak candidates, plus 5 more surfaced by
reading what the confirmed functions themselves call:

| Address | Name | Note |
|---|---|---|
| `0x13c48` | `z_setup_new_thread` | Settled by its two callers: the main-thread creation call (`0x2000e058` stack, size `0x800`, prio 1, `K_ESSENTIAL`) and the idle-thread creation call (`0x140*n` stack, prio `0xf`) — field layout matches `kernel/thread.c` exactly. |
| `0x13e74` | `z_impl_k_msgq_get` | All six `k_msgq` struct offsets match the already-confirmed `z_impl_k_msgq_put`'s probe exactly. |
| `0x143d8` | `update_cache` | **Not** the round-2 lead's guess (`z_sched_lock_reschedule`) — that function takes a lock key and calls `reschedule`; this one does neither. Confirmed instead as `sched.c`'s static `update_cache(preempt_ok)` by its actual branch structure. |
| `0x145b0` | `z_pend_curr` | |
| `0x14678` | `reschedule` | |
| `0x1d714` | `z_unpend_first_thread` | |
| `0x13f28` | `z_impl_k_mutex_lock` | Caveat: implements a pre-`held_mutexes`-rework mutex design (`owner_orig_prio` at `+0x10` where the current `refs/zephyr` has `held_node`) — confirms this firmware runs an **older Zephyr** than the reference checkout, consistent with the version-drift finding in `docs/ZEPHYR-RTOS-MATCH.md`. Identity is solid; exact upstream revision is not. |
| `0x14d70` | `z_impl_k_timer_start` | Same older-Zephyr caveat (`timer_lock`/`timer_arm` added later upstream). |
| `0x14488` | `ready_thread` | |
| `0x14520` | `pend_locked` | |
| `0x1d64a` | `z_ready_thread` | |

Also fixed a **MANIFEST.csv sync bug** found while applying this batch: `CLOCK_SetClkDiv`
(`0x1a6e0`) and `USART_Enable9bitMode` (`0x1aef2`) were already named in `src/` (with their own
"exact byte match" comments from an earlier session) but `MANIFEST.csv` still listed them as
`FUN_*` — the rename had never been mirrored into the manifest. Corrected; no new identification,
just a bookkeeping fix.

## Explicitly not applied (left as leads for a future pass)

`z_add_timeout` (`0x14a98`), `z_abort_timeout` (`0x1d878`), `unpend_thread_no_timeout` (`0x1d5d4`),
a thread-priority-set helper (`0x1d3e4`), the `z_swap` family (`0xbf0c`), and a time-slice-reset
helper (`0x14388`) — all role-inferred from call context but not independently content-verified
to the bar used above.
