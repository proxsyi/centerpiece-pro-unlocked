# Round 3 summary

Details and evidence: `FINDINGS_ROUND3.md`. Proposed renames (27 rows, with a confidence tier): `RENAMES_ROUND3.csv`.
`firmware_src/MANIFEST.csv` was not modified.

## Goal A: new NXP drivers

* **One real match: `lpc_dma` (LPC DMA driver), 16 functions.** Confirmed by hand against `fsl_dma.c` and by literals in the
  binary that match the LPC55S69 headers exactly (DMA0/DMA1 NS bases, clock/reset/IRQ tables, `5000 == kStatus_DMA_Busy`, 23-channel loop).
  14 are content-verified, `DMA_SetChannelXferConfig` (0xd9e8) is content-verified and corrects the tool's wrong pick of
  `DMA_CreateDescriptor`, and `DMA_SetCallback` (0x1ab50) is positional only.
* **The other new drivers are not in this firmware.** The binary has no reference to the base address of CRC, WWDT, MRT, RTC, TRNG,
  CASPER, POWERQUAD or UTICK. Their scorer hits are shape coincidences (tiny functions, margins under 0.14). No renames.
* **Not compilable here:** `lpc_minispi`, `lpc_miniusart`, `lpc_rit`, `lpflexcomm` (other SoCs; only LPC55S69 headers exist in `refs/`),
  and `powerquad_cmsis` (needs CMSIS-DSP `arm_math.h`, absent). 16 of 33 source units build. `lpc_i2c` and `casper` needed small shims
  (stated in the findings); `lpc_i2c` gave only weak hits.
* The new references make the scorer's HIGH rule slightly less safe (cross-opt false positives 4 -> 8, `SCTIMER_GetDefaultConfig`
  HIGH -> CAND), all among sibling functions inside the new libraries. That is why the DMA names were verified by hand rather than taken from HIGH.

## Goal B: the five weak Zephyr leads

| Address | Lead | Verdict |
|---|---|---|
| `0x13c48` | `z_setup_new_thread` | **Confirm.** Callers are the main- and idle-thread creation; body matches field by field. One unexplained zero-byte store at `+0x70`. |
| `0x13e74` | `z_impl_k_msgq_get` | **Confirm.** All six `k_msgq` offsets equal the reference probe; same flow as the already-confirmed `msgq_put`. |
| `0x13f28` | `z_impl_k_mutex_lock` | **Confirm, with caveat.** Firmware is the older mutex design (`owner_orig_prio` at `+0x10`); `refs/zephyr` 4.5.99 differs in the timeout tail. Identity not in doubt, upstream revision unverified offline. |
| `0x143d8` | `z_sched_lock_reschedule` | **Lead's name rejected.** It is `update_cache(preempt_ok)`; the lead takes a key and calls reschedule, this one does neither. |
| `0x14d70` | `z_impl_k_timer_start` | **Confirm, with caveat.** Layout and call structure match; refs differ (`timer_lock`, `timer_arm`). |

Version note: the firmware's Zephyr is older than `refs/zephyr` (`4.5.99`) in several independent places, which is why Dice was low for
these even though they are right.

## Rest of the kernel cluster

* The scorer is **not reliable here**: 162 unnamed functions have a Zephyr top-1, almost all CAND with margin under 0.18, and in at least
  one clear case the top-1 contradicts the call roles (`0x145b0` ranked `z_fatal_error`, actually `z_pend_curr`).
* Hand-reading the helpers the confirmed functions call gave six more names: `ready_thread` (0x14488), `pend_locked` (0x14520),
  `z_pend_curr` (0x145b0), `reschedule` (0x14678), `z_unpend_first_thread` (0x1d714), `z_ready_thread` (0x1d64a).
* Unverified leads left unnamed: `z_add_timeout` (0x14a98), `z_abort_timeout` (0x1d878), `unpend_thread_no_timeout` (0x1d5d4), thread-priority-set
  (0x1d3e4), `z_swap` family (0xbf0c), time-slice reset (0x14388). Two earlier HIGH results (`0x1a6e0 CLOCK_SetClkDiv`, `0x1aef2
  USART_Enable9bitMode`) are still unapplied and were not re-checked.
* Beyond those, I found nothing else I could defend. There may be more below the scorer's resolution; I did not guess.

## Totals if you accept every proposed row

27 new names (16 DMA: 14 content-verified + the header-inline `DMA_SetChannelXferConfig` + the positional `DMA_SetCallback`; 5 Goal B; 6 kernel helpers): 778 -> 751 unnamed functions.
Hold back if you want the strictest bar: `0x1ab50` (positional), `0x13f28` and `0x14d70` (older-revision caveats), `0x14488`/`0x14520`/`0x1d64a` (tier B).

## Reproduce

`sh report/tools_v3/run_all3.sh` after the v1 and v2 rebuilds. New code only in `report/tools_v3/`; caches in `report/work`, `work2`, `work3`.
