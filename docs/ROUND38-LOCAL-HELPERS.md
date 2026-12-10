# Round 38 — GPIO, clock, and state helpers

**Date:** 2026-12-05  
**Scope:** static/offline firmware analysis only; zero-linked Thumb addresses. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Applied 12 **local behavior labels**. These are descriptive names for observed bodies, not exact Zephyr, MCUX-SDK, or other vendor-symbol attributions. The pass also corrected three decompiler artifacts where raw caller/register evidence established the actual local ABI.

The generated progress tool reports **428/917 named functions (46.67%)**, up from 416/917. **31** additional names are needed for 459/917 (50.05%).

## Artifact and method

Analyzed `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, with SHA-256 re-derived while writing this report:

`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

Each listed body was disassembled in Thumb mode from its exact manifest range. Literal-pool values and direct raw callers were checked against the pinned image. Local labels are kept separate from upstream identity claims.

## Applied labels and evidence

| Address | Label | Verified body and caller/ABI evidence |
|---|---|---|
| `0x000064e4` | `set_gpio_pin_13_and_cache_state` | One 32-bit state argument is forwarded to `gpio_pin_set` for pin 13 and its low byte is stored at `0x200098e8`. All six raw direct-call sites set or normalize the input to 0/1. This is a wrapper, not the GPIO API implementation. |
| `0x000065c0` | `set_gpio_pin_23_and_cache_state` | Same wrapper pattern for pin 23; stores the low byte at `0x200098e9`. Six raw direct-call sites were found; observed argument setup supplies a 0/1 state. |
| `0x0000698c` | `set_gpio_dt_spec_0x20510_and_cache_state` | Calls `gpio_pin_set_dt` with the descriptor at `0x20510` (device pointer `0x1e230`, pin 28), then stores the low-byte state at `0x20009977`. Four raw direct calls; the wrapper forwards the caller's state. |
| `0x00006a00` | `set_gpio_dt_spec_0x20508_and_cache_state` | Calls `gpio_pin_set_dt` with the descriptor at `0x20508` (device pointer `0x1e248`, pin 22), then stores the low-byte state at `0x20009976`. Four raw direct calls. |
| `0x00006d38` | `record_scaled_sys_clock_ticks_and_flag` | Calls the divisor-10 clock helper, stores its 64-bit result at `0x20003b10`, and stores the one-byte argument at `0x20009979`. Its sole raw caller normalizes the input byte to 0/1. |
| `0x0000752c` | `check_global_value_matches_0x20878` | No-argument check: compare the word at `0x20006548` with literal `0x20878`; return 0 on equality, otherwise `0xffffffed` (-19). Four raw direct calls; no broader object meaning is asserted. |
| `0x00003c6c` | `is_global_state_byte_nonzero` | Loads the byte at `0x200094b6` and returns a normalized boolean. Nine raw direct calls use the result in conditional paths; only four call expressions are present in the current decompiled source tree. The flag's application meaning remains unresolved. |
| `0x0000859c` | `clear_three_word_global_state` | No-argument helper writes zero to three consecutive 32-bit words beginning at `0x2000121c`. Its single raw direct caller supplies no arguments. The state object's purpose is not inferred. |
| `0x00013a3c` | `zero_ram_region` | No-argument helper fills `[0x20001a00, 0x20009c94)` with zero (length `0x8294`) through the byte-fill thunk. The startup caller invokes it before the next initialization call. This does **not** establish that the range is `.bss` or identify its ownership. |
| `0x000081a4` | `advance_if_first_word_matches` | Compares the first word at the input pointer to literal `0x209d4`; returns the pointer advanced by 8 bytes on a match, otherwise null. All three raw direct call sites pass a pointer in `r0`. At caller `0x173ee`, raw code preserves its first argument in `r0`; the decompiled call omitted it, so the source call was corrected to pass `(int *)param_1`. |
| `0x0001629e` | `get_sys_clock_ticks_divided_by_10` | Calls the existing `sys_clock_tick_get` entry via a thunk, sets the 64-bit divisor to 10, and calls the 64-bit division helper at `0x00a6c`. Five raw direct callers consume the result in `r0/r1` as 64-bit data (or use its low word). The source had a `void` prototype and discarded the helper result; it was corrected to return `undefined8` and to pass the four raw arguments, removing a stale fifth `in_r3`. This is a local wrapper, not a claim that it is itself a Zephyr API. |
| `0x000069f4` | `get_cached_sys_clock_ticks_divided_by_10` | Returns the 64-bit word at `0x20003b08`. Its sole raw caller subtracts this value from the current scaled clock reading before checking a threshold. The name describes the observed use; the stored value's lifetime/writer set is not claimed complete. |

## Deliberately left unresolved

`0x000069b4` writes the same cached 64-bit location on one branch, but the decompiled definition has a one-argument prototype while some decompiled caller expressions include additional arguments. It remains unnamed pending a complete caller/ABI reconciliation. Other unmatched upstream identities and the meaning/ownership of the state globals above also remain open.

## Verification

After the edits, the progress counter returned 428/917; all 917 source-header address/name pairs reconcile with all 917 manifest rows. The focused progress-library unit test passed, and `git diff --check` passed. This round made no device, build, flash, reset, commit, or push changes.
