# Manual re-verification sweep: 7 high-confidence matches missed by the automated batch

**Scope:** static analysis only, no device access. Context: the round-1 automated
signature-matching pass (`docs/AUTOMATED-SIGNATURE-MATCH.md`) deliberately applied a
conservative `HIGH` bar and left everything else in `research/automated-signature-match-20261202/
CANDIDATES.md` as unverified leads. This pass manually read a subset of those candidates —
specifically ones with high Dice score and/or high evidence that the automated bar's margin/
"twin family" penalties had excluded — against the actual upstream source, by hand, to render a
human verdict either way.

## Confirmed and applied (7)

| Address | Name applied | Verification |
|---|---|---|
| `0x1a740` | `RESET_SetPeripheralReset` | Exact register-math match against `fsl_reset.c`: `regIndex = param>>16`, `bitMask = 1<<(param&0xffff)`, write `PRESETCTRLSET[regIndex]`, poll `PRESETCTRLX[regIndex]` until the bit reads back set — field-for-field identical to the real source. |
| `0x1a85a` | `LPADC_GetConvResultBlocking` | **Corrected the automated tool's own top-1 pick** (`LPADC_GetConvResult`, Dice 0.947): the candidate *loops* re-reading `RESFIFO[index]` until a valid-bit test passes before unpacking fields — that's the *blocking* variant's control flow, not the non-blocking one-shot read, even though the non-blocking variant scored higher on raw token similarity. Field-unpack shifts (cmdSrc/loopCnt/trigSrc/convValue) match either way. |
| `0x1bcf0` | `lfs_pair_isnull` | Logical equivalence to `pair[0] == LFS_BLOCK_NULL \|\| pair[1] == LFS_BLOCK_NULL` confirmed by De Morgan rearrangement of the candidate's nested-if form. |
| `0x1d564` | `cancel_async_locked` | Exact bit-for-bit match of the return-value logic (`busy = flags & 0xf; if busy, set CANCELING bit, return busy \| 2`) against Zephyr `kernel/work.c`'s `work_busy_get_locked` + `flag_set(K_WORK_CANCELING_BIT)` sequence. Documented fully in `docs/ZEPHYR-RTOS-MATCH.md`'s cross-corroborated set (called from dispatcher case 1, `docs/HARDWARE-SOFTWARE-MAP.md`). |
| `0xf8fc` | `CLOCK_GetPLL0InClockRate` | Exact switch-case structure match against `fsl_clock.c`: case 0 returns a fixed constant (`CLK_FRO_12MHZ`), case 1 calls `CLOCK_GetExtClkFreq`, case 2 calls `CLOCK_GetFro1MFreq`, matching the candidate's switch arms exactly (including which already-named functions it calls). |
| `0xf92c` | `CLOCK_SetPLL0Freq` | Exact field-by-field, bit-shift-exact match against `fsl_clock.c`'s first half: `SYSCON->PLL0CTRL = pllctrl`, `PLL0NDEC = pllndec \| (1<<NREQ_SHIFT)`, `PLL0PDEC = pllpdec \| (1<<PREQ_SHIFT)`, `PLL0SSCG0 = pllsscg[0]`, `PLL0SSCG1 = pllsscg[1] \| MD_REQ \| MREQ` — every constant (`0x100`, `0x20`, `0x4000002`) and field offset matches. |
| `0x11a0c` | `lfs_fs_size_` | Exact call-shape match: `lfs_fs_traverse_(lfs, <counting callback>, &size, false)`, matching `lfs_fs_size_`'s only body line in `lfs.c`. |
| `0x1bd04` | `lfs_pair_cmp` | Logical equivalence to the 4-way OR (`a[0]==b[0] \|\| a[1]==b[1] \|\| a[0]==b[1] \|\| a[1]==b[0]`) confirmed via case-by-case trace of the candidate's nested-if restructuring (a compiler optimization of the same boolean expression, not a different algorithm). |

## Explicitly not applied

Everything else in `CANDIDATES.md`'s ~150 remaining rows was spot-checked by category and left
unrenamed: the FreeRTOS `tasks.c`/`queue.c`/`event_groups.c`/`timers.c`/`stream_buffer.c` leads
are the same cluster `docs/ZEPHYR-RTOS-MATCH.md` already explains is mis-attributed (the real
kernel is Zephyr; most of these rows are low-Dice/zero-evidence noise from scoring Zephyr-shaped
code against the wrong reference library and were superseded by round 2's Zephyr-specific pass,
not independently re-examined row-by-row here). `0xa9c` (an `__aeabi_*` softfloat-helper caller
mis-scored against `lfs_file_read`) was checked and explicitly rejected — it is not littlefs code.

## Progress impact

150 → 157 named functions this pass (0xf604/0xf634/0xfb00 from the same candidate list turned out
to already be named from the original 62-batch — `CANDIDATES.md` predates/wasn't regenerated
after that application, so its "current name" column was stale for those three; no double-count).
