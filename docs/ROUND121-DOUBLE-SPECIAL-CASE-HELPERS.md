# Round 121 — software-double special-case helpers

Static/offline reconstruction only. Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Reconstructed entries

### `0x684` — `handle_double_multiply_special_cases`

The raw entry is the conditional direct-call target at `0x4c4` inside `__aeabi_dmul` (`bleq 0x684`). At entry, `r0`–`r3` still hold the two 64-bit operands; the caller has derived exponent fields in `r4`/`r5`, a sign-related value in `r6`, and the `0x7ff` exponent mask in `r12`. The helper handles zero, all-ones exponent, and subnormal paths. It can return a special result by popping the caller's saved `{r4,r5,r6,lr}` frame; on the subnormal path it branches to the shared normalizer at `0x644` and returns through `lr` to the multiply continuation at `0x4c8`.

The helper's contiguous raw body is `[0x684,0x6fc)`, 120 bytes. Its final local return is `pop {r4,r5,r6,pc}` at `0x6fa`; the next entry begins at `0x6fc` with `__aeabi_ddiv`'s `push {r4,r5,r6,lr}`. The former 184-byte manifest/source extent crossed 64 bytes into that next entry and is corrected to 120 bytes.

### `0x86a` — `handle_double_divide_special_cases`

The raw entry is the conditional direct-call target at `0x718` inside `__aeabi_ddiv` (`bleq 0x86a`). The caller preserves the original operand words in `r0`–`r3`; `r4`/`r5` hold exponent state and `r12` holds the `0x7ff` mask. The helper handles zero, all-ones exponent, and subnormal cases. It can branch into shared return blocks that pop the divider's saved frame; subnormal normalization branches through `0x644` and returns through `lr` to the divider continuation at `0x71c`. The bounded linear entry extent remains `[0x86a,0x8cc)`, 98 bytes, ending in an unconditional branch to shared result code at `0x6f2`.

## Shared gap classification

The 64-byte interval `[0x644,0x684)` is executable code, not padding. It shifts and normalizes the two operand mantissas using the live `r0`–`r5`/`r12` state and returns through `bx lr` at `0x668` or `0x682`. The raw branch targets into this interval are the conditional branches at `0x69e` and `0x8b6`, both from within the two special-case helpers. No separate call-site, independent prologue, or distinct function-pointer entry was established, so the interval remains a shared control-flow block and is not added as a third function.

Both source helper calls now explicitly pass the four observed `r0`–`r3` words. The raw helpers also consume ambient internal state (`r4` and `r12`) and may unwind their caller's saved frame; the ordinary `ulonglong` C return model is explanatory and does not encode that non-local exit. This limitation is retained in the source comments rather than inventing a status argument or a structured-C control path.

## Validation snapshot

- Coverage: 685/970 (70.62%), with 285 unnamed entries.
- The current adjacent-extent sweep reports 545 positive gaps and 29 overlaps; raw census completeness remains provisional.
- All 970 manifest rows reconcile to unique source headers with matching names and sizes; manifest and per-file source-header order checks pass.
- `python3 tools/progress.py` and `python3 tools/treemap.py` completed; the treemap contains 21 modules.
- `python3 -m unittest discover -s tests`: 1 test passed. `git diff --check`: clean.

No device interaction, firmware build, flash, reset, commit, or push was performed.
