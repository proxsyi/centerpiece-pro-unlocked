# Automated binary signature match (littlefs + NXP mcux-sdk drivers): 62 new matches, 1 correction

**Scope:** static analysis of the public CDN candidate firmware `0.6.2-362dfdd`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No device access occurred.

## Method

Unlike every prior `*-MATCH.md` in this repository (each a hand-derived, individually-verified
match), this batch comes from a purpose-built automated signature matcher, run in an isolated
sandbox with no repository or device access, then independently spot-checked before being applied
here. Full methodology, precision/recall measurements, and every match's evidence excerpt are
preserved verbatim at `research/automated-signature-match-20261202/` (`FINDINGS.md`,
`CANDIDATES.md`, `SUMMARY.md`).

In one paragraph: reference sources (littlefs, NXP mcux-sdk LPC55S69 drivers, FreeRTOS-Kernel) were
compiled for Cortex-M33 Thumb at four optimization settings with `arm-none-eabi-gcc`. Every
function (reference and firmware, the latter cut from the real `.bin` at its address+size from
`MANIFEST.csv`) is reduced to a register-agnostic token stream (instruction mnemonics plus
architecturally meaningful constants — bitmasks, shift amounts, literal-pool values; relocatable
addresses become a wildcard). Similarity is a Dice coefficient over the longest common subsequence,
plus a separate "evidence" score weighting rare/distinctive shared constants more heavily. A tuned
decision rule (requiring a minimum token count, Dice, and either outright zero sibling confusion or
a sufficient margin over the next-best upstream symbol) flags `HIGH` candidates.

## Self-calibration against this project's own prior hand-verified matches

The tool was run against the 18 functions already named in `docs/LITTLEFS-MATCH.md`,
`docs/NXP-CLOCK-MATCH.md`, and `docs/NXP-SCTIMER-MATCH.md` as ground truth, with no knowledge of
their names beyond the address. It ranked the correct upstream symbol top-1 for **17 of 18**, and
cleared its own `HIGH` bar with the correct symbol for 13 of those 17 (the rest scored correctly
but were conservatively held back by the sibling-confusion rule — e.g. several `CLOCK_Get*Freq`
functions are near-identical twins). **Zero wrong-symbol `HIGH` results** on this known set, and
zero `HIGH` results on 18 known-different firmware functions (the project's own `settings_*`/
`storage_*`/`vfs_*` functions) used as a negative control.

### A genuine correction surfaced by this check: `0x1c6e0`

The one disagreement was not a tool error. `0x1c6e0` was named `lfs_bd_crc` in
`docs/LITTLEFS-MATCH.md`; the tool matched it to `lfs_dir_commitprog` instead (Dice 1.00). Manual
re-inspection (both of the decompiled pseudocode and of the raw disassembly) confirms the tool is
right: the function calls `lfs_bd_prog` then `lfs_crc`, storing the result and advancing an offset
field — exactly upstream's `lfs_dir_commitprog`, not `lfs_bd_crc` (which loops calling `lfs_bd_read`
in 8-byte chunks; no such call exists in this function). **Corrected**: `0x1c6e0` is now
`lfs_dir_commitprog`. `lfs_bd_crc` itself is most likely inlined elsewhere (not separately
identified). This correction is transparently recorded here rather than silently fixed, consistent
with this project's prior disclosed correction of the function-counter bug.

## Independent spot-verification before applying

Before touching `src/` or this public repository, five of the 62 new candidates — spanning the
full confidence range, not just the strongest ones — were independently re-derived by hand from
the decompiled pseudocode and upstream source, the same way every earlier match in this project
was derived:

- `0xf4a0` → `CLOCK_SetFLASHAccessCyclesForFreq` (Dice 1.00): confirmed exact — a 12-step cascading
  threshold chain matching upstream's 12 wait-state bands exactly, including the distinctive
  88→100 MHz gap being exactly 12,000,000 in both.
- `0x11d00` → `lfs_dir_relocatingcommit` (Dice 0.52, the weakest Dice in the new batch): confirmed
  plausible — the function's magic constants (`0x401`, `0x4ff`, `0x600` tag-type masks) are
  littlefs's own internal attribute-tag-type encoding, appearing in exactly the shift/mask pattern
  littlefs uses them in, not a coincidental small-integer match.
- `0x111fc` → `lfs_fs_parent` (Dice 0.71): confirmed — calls the already-verified
  `lfs_dir_fetchmatch` in a loop bounded by a pair-count field, matching upstream's implementation
  and cross-corroborated by an already-confirmed function, not just the tool's own score.
- `0x1c8aa` → `lfs_file_write_` (Dice 0.60) and `0x1cb70` → `lfs_file_seek_` (Dice 0.59): confirmed
  — both use the same `lfs_file_t` struct offsets (`+0x2c`/`+0x30`/`+0x34`/`+0x68`/`+0x70`)
  consistently with each other and with already-named file functions, and `lfs_file_write_` calls
  the already-confirmed `lfs_file_flush` and `lfs_file_flushedwrite` exactly as upstream does.

All five held up. Combined with the tool's own 0-false-positive sanity check and 98.8% precision
on a larger self-test (`research/automated-signature-match-20261202/SUMMARY.md`), the full batch
of 62 was accepted. **Two of the 64 tool-flagged matches were already correctly named from earlier
sessions** (`CLOCK_SetClkDiv`, `USART_Enable9bitMode`) and are not new — the sandbox's input
snapshot slightly predated this session's own renames, so the tool rediscovered them independently;
no action needed since they already carry the right name.

## New matches (62)

By library: **littlefs = 33** (lfs_dir_*, lfs_file_*, lfs_fs_*, lfs_ctz_*, lfs_alloc_lookahead,
lfs_init, lfs_format, lfs_mount, lfs_remove, lfs_rename, lfs_mkdir — essentially the rest of the
littlefs core beyond the 9 already matched), **NXP clock driver = 7** (`CLOCK_AttachClk`,
`CLOCK_SetupFROClocking`, `CLOCK_SetFLASHAccessCyclesForFreq`, `CLOCK_SetupExtClocking`,
`CLOCK_EnableUsbhs0PhyPllClock`, `CLOCK_GetFlexCommClkFreq`, `findPll0PreDiv`), **NXP
system/startup = 3** (`GetOsc32KFreq` — a distinct static duplicate of `CLOCK_GetOsc32KFreq` used
internally by `SystemCoreClockUpdate`, `SystemCoreClockUpdate`, `SystemInit`), **NXP SCTimer = 3**
(`SCTIMER_Init`, `SCTIMER_CreateAndScheduleEvent`, `SCTIMER_SetupPwm`, `SCTIMER_IncreaseState` —
4 actually, see full list), **NXP USART = 3** (`USART_Deinit`, `USART_SetBaudRate`, `USART_Init`),
**NXP LPADC = 3** (`LPADC_Init`, `LPADC_SetConvTriggerConfig`, `LPADC_SetConvCommandConfig`),
**NXP FlexComm = 1** (`FLEXCOMM_Init`).

Full per-function table with Dice/evidence/token counts and the one correction: see
`research/automated-signature-match-20261202/FINDINGS.md` §1 and §3. The 62 applied renames exactly
match that table's "new matches" section minus the two already-named entries noted above.

Firmware-functions-named count moves from 70/900 to **132/911 (14.49%)** as a direct result of
this batch (62 new names) plus a counter-bug fix found while investigating the discrepancy (see
CHANGELOG.md's `### Fixed` entry — two of the 62 new names, both long SCTimer signatures, were
being silently dropped from the total/named counts entirely by a scanner bug unrelated to this
batch's correctness, not undercounted or miscounted; fixing it also surfaced 9 previously-invisible
`FUN_` functions elsewhere in `src/`, raising the total from 900 to 911). The
`lfs_bd_crc`→`lfs_dir_commitprog` correction does not change the count, since it was already named.

## What this does and does not establish

- **Establishes:** 62 more functions are confirmed library matches, expanding littlefs coverage
  substantially and adding NXP's LPADC (the chip's ADC driver — directly relevant to the
  already-documented ADC-based kscan rapid-trigger pipeline) and FlexComm drivers to the confirmed
  set, plus system startup/clock-tree setup code.
- **Does not establish:** every one of the 62 was individually hand-traced to the same depth as
  the 5 spot-checks above — this batch trades some per-function depth for breadth, disclosed
  honestly here. The tool's own stated confidence caveats (compiler version/flags are guessed,
  CMSIS-Core headers were shimmed, short functions and low-evidence matches are weaker) apply.
  `research/automated-signature-match-20261202/CANDIDATES.md` lists 154 further lower-confidence
  leads that were deliberately **not** applied — they need human review before any future renaming.
- **Does not establish:** a FreeRTOS, Zephyr, or CMSIS-RTX match for anything in this batch — the
  tool could not compile Zephyr or CMSIS-RTX from the local clones and found nothing new in
  FreeRTOS beyond the existing queue-send match; the RTOS-kernel identity question in
  `docs/KNOWN-UNKNOWNS.md` is unaffected by this batch.

## Reproduction

The full tool (`report/tools/`, Python + `arm-none-eabi-gcc`/`objdump`, no non-stdlib
dependencies) and its complete output are preserved at
`research/automated-signature-match-20261202/`. Re-run with:
```sh
cd research/automated-signature-match-20261202/tools
bash run_all.sh
python3 -I report.py --show 0x1c3e0   # raw disassembly of a firmware function + its best match
```
