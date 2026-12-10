# Round 156 — four-byte payload wrapper to `0x6c3c`

## Reconstructed entry

- Address: `0x162d4`
- Extent: `[0x162d4, 0x162ea)` — 22 bytes
- Name: `call_0x6c3c_with_first_arg_9_and_r0_as_4_byte_payload_return_r0`
- Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, analyzed offline as zero-linked Thumb code
- Raw bytes: `07 b5 04 22 01 90 0d eb 02 01 09 20 f0 f7 ac fc 03 b0 5d f8 04 fb`

The wrapper saves the incoming `r0` word at `[sp+4]`, passes that address in `r1`, sets `r0=9` and `r2=4`, then calls `0x6c3c`. Its epilogue discards the three saved input-register slots, reloads the saved return address into `pc`, and leaves the callee's `r0` result unchanged. The source model therefore accepts one explicit input word and returns the `0x6c3c` result; it no longer invents three extra inputs or a fifth target argument.

The target `0x6c3c` consumes `r0`–`r2`. At entry it loads a literal into `r3` before reading through it, overwriting the wrapper's forwarded incoming `r3`; the target's incoming fourth register is therefore not an additional payload argument. The source wrapper models the stack word as `(undefined1 *)&param_1` and calls `FUN_00006c3c(9, ..., 4)`.

## Caller evidence

A full-image Thumb-2 `BL` scan found one direct call to `0x162d4`, at `0x6aee`, inside the cataloged 24-byte caller `[0x6ae4, 0x6afc)`, `store_input_if_less_than_7_then_call_0x162d4`. Raw code accepts `r0 < 7`, stores the input to the word at `0x640c`, calls the wrapper with `r0` unchanged, then sets `r0=0` for its own return. The wrapper result is thus discarded by this caller. The source call now forwards `param_1`.

## Verification and limits

- Added `tests/test_four_byte_payload_wrapper_round156.py` before production edits. The first focused run failed on the old manifest label and the caller's missing argument; the raw wrapper/ABI checks passed.
- Focused regression tests after the edit: 3/3 passed. They check exact bytes/extent, the first-register clobber in `0x6c3c`, one direct raw caller and its manifest owner, caller register setup, source arity, and preservation of the target return.
- No semantic interpretation of the first argument `9` beyond its raw value is claimed. The direct call establishes a static caller, not runtime reachability of that caller.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, push, or deployment.
