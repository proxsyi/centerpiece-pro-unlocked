# Manual re-verification sweep: 7 high-confidence matches missed by the automated batch

**Scope:** static analysis only, no device access. Context: the round-1 automated
signature-matching pass (`docs/AUTOMATED-SIGNATURE-MATCH.md`) deliberately applied a
conservative `HIGH` bar and left everything else in `research/automated-signature-match-20261202/
CANDIDATES.md` as unverified leads. This pass manually read a subset of those candidates —
specifically ones with high Dice score and/or high evidence that the automated bar's margin/
"twin family" penalties had excluded — against the actual upstream source, by hand, to render a
human verdict either way.

## Confirmed and applied (15)

| Address | Name applied | Verification |
|---|---|---|
| `0x1bde0` | `lfs_deinit` | Exact match against `lfs.c`: three `if (!cfg-><buffer>) lfs_free(<cache>.buffer)` conditional frees (rcache/pcache/lookahead), field-for-field — cfg pointer at `+0x68`, buffer-presence checks at cfg `+0x30/+0x34/+0x38`. |
| `0xc604` | `lfs_free` | The helper called 3× by `lfs_deinit` exactly where `lfs_free` appears in the real source (`lfs_util.h`'s `lfs_free`); not independently verified byte-for-byte but the call-site match is unambiguous. |
| `0x1c1b2` | `lfs_ctz_traverse` | Structural match: loop over a block-traversal index calling a caller-supplied callback until it signals done or the index reaches 0 — matches `lfs_ctz_traverse`'s `while(true) { cb(data, head); if (index==0) return 0; ... }` exactly. |
| `0x1bfdc` | `lfs_dir_fetch` | Exact match: a thin 1-call wrapper around `lfs_dir_fetchmatch` with no extra logic, matching the real source's `return lfs_dir_fetchmatch(lfs, dir, pair, -1, -1, NULL, NULL, NULL);` one-liner. |
| `0x1bf88` | `lfs_dir_get` | Same pattern: a thin 1-call wrapper around `lfs_dir_getslice`, matching the real source's one-line body exactly. |
| `0x1bd56` | `lfs_gstate_hasmovehere` | Exact match: `tag_type1(tag) && lfs_pair_cmp(pair,...)==0`, matching the real source's `lfs_tag_type1(a->tag) && lfs_pair_cmp(a->pair, pair) == 0` bit-shift-for-bit-shift. |
| `0x1bff6` | `lfs_fs_pred` | Exact loop-structure match: initializes `tail = {0,1}`, loops `while (!lfs_pair_isnull(tail))` comparing against the target pair via `lfs_pair_cmp`, returning 0 on match — matches the real source's directory-predecessor search exactly. |
| `0x1bd26` | `lfs_tag_dsize` | Sign-extend/mask-and-adjust formula consistent with the real `sizeof(tag) + lfs_tag_size(tag + lfs_tag_isdelete(tag))` (the `+4` is `sizeof(tag)`; the conditional `+1` before masking handles the delete-marker adjustment). Lower confidence than the others above — the full `lfs_tag_size`/`lfs_tag_isdelete` inline expansion was not independently re-derived bit-for-bit — but Dice 1.0 plus a consistent partial trace. |
| `0x1a740` | `RESET_SetPeripheralReset` | Exact register-math match against `fsl_reset.c`: `regIndex = param>>16`, `bitMask = 1<<(param&0xffff)`, write `PRESETCTRLSET[regIndex]`, poll `PRESETCTRLX[regIndex]` until the bit reads back set — field-for-field identical to the real source. |
| `0x1a85a` | `LPADC_GetConvResultBlocking` | **Corrected the automated tool's own top-1 pick** (`LPADC_GetConvResult`, Dice 0.947): the candidate *loops* re-reading `RESFIFO[index]` until a valid-bit test passes before unpacking fields — that's the *blocking* variant's control flow, not the non-blocking one-shot read, even though the non-blocking variant scored higher on raw token similarity. Field-unpack shifts (cmdSrc/loopCnt/trigSrc/convValue) match either way. |
| `0x1bcf0` | `lfs_pair_isnull` | Logical equivalence to `pair[0] == LFS_BLOCK_NULL \|\| pair[1] == LFS_BLOCK_NULL` confirmed by De Morgan rearrangement of the candidate's nested-if form. |
| `0x1d422` | `flag_test_and_clear` | Clears the selected bit in the flags word and returns its prior value; matches both pinned Zephyr `kernel/work.c` helpers. |
| `0x1d456` | `notify_queue_locked` | Null-checks the work queue and calls `z_sched_wake(&queue->notifyq, 0, NULL)`; raw caller passes its queue after enqueueing. Matches `kernel/work.c` in v2.7.0 and v3.2.0. |
| `0x1d464` | `cancel_async_locked` | Removes the queued work node and returns low work-state flags with the canceling bit; matches both pinned Zephyr sources. |
| `0x1d564` | `k_work_cancel` | BASEPRI lock wrapper around `0x1d464`; the previous assignment put the helper's name on its public wrapper. Corrected in the 2026-12-03 work-cancellation follow-up below. |
| `0x1d7ea` | `z_sched_wake` | Wait-queue wake helper: stores return data, unpends the thread, aborts its timeout, readies it, and returns whether one was woken; matches pinned Zephyr `kernel/sched.c` behavior and ABI. |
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

## 2026-12-03 follow-up: Zephyr work-cancellation helpers

Corrected the prior address attribution: `0x1d564` is the BASEPRI-protected
`k_work_cancel` wrapper, not the helper itself. It preserves the work pointer,
calls `0x1d464`, restores BASEPRI, and returns the helper's status. The exact
status calculation and queue unlink are in `cancel_async_locked` at `0x1d464`.
Its body matches Zephyr `kernel/work.c` at both v2.7.0 and v3.2.0. The helper
uses the `flag_test_and_clear` primitive at `0x1d422`, which also matches the
same source's implementation. The observed `k_work_cancel` call sites pass
work-item pointers; `0x3184` calls it on five distinct globals.

`0x1d456` is `notify_queue_locked`: raw Thumb instructions null-check the queue,
form `queue + 0xe0`, and call `0x1d7ea` with `(0, NULL)`, preserving its boolean
result. Its raw caller at `0x14134` passes the queue after enqueueing work.
`0x1d7ea` is `z_sched_wake`; its wait-queue selection, return-data stores,
unpend, timeout abort, ready operation and boolean result match Zephyr
`kernel/sched.c` at v2.7.0 and v3.2.0. The pinned queue structure places
`notifyq` at the firmware-observed offset. Full byte-range hashes and source
pins are recorded in `docs/ROUND8-ZEPHYR-WORK-CANCEL.md`.

References were read from pinned Zephyr tags v2.7.0
(`3f826560aaf81a444018293bd6acce3c339fe150`) and v3.2.0
(`4256cd41df6c60f1832fd2deb14edc30ac7debab`). The exact `kernel/work.c`
SHA-256 values are `498dd9705d55ab4e29304fd61dc69ca01b55b270185deb740de181e7430f9bcf`
and `4cd07ae62b80ad5e8e56018a91f7658bd656be19ae47d55fb790451e3fe931fa`,
respectively. These comparisons support the symbol identities, not the exact
Zephyr revision used by the firmware.

`0x1d59c` remains `FUN_0001d59c`: it composes timeout-abort and work-cancel
behavior consistent with delayable-work cancellation, but its caller at
`0x170e4` compares its returned low work-state flags against `-0x77`. That
caller/result discrepancy is unresolved, so no upstream symbol is assigned.
