# Round 147 — exact-word pointer filter at `0x9610`

## Result

Renamed the existing 14-byte entry at `0x9610` to `select_r0_plus_8_if_first_word_is_0x21934_else_zero` and corrected its source caller's missing `r0` argument.

The pinned firmware image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`) is analyzed as raw Thumb code at base zero. The exact function extent is `[0x9610,0x961e)`. It reads the 32-bit word at incoming `r0`, compares it to the little-endian literal at `0x9620` (`34 19 02 00`, value `0x21934`), returns `r0+8` on equality, and returns null otherwise. A following NOP occupies `[0x961e,0x9620)`; the next cataloged entry begins at `0x9624`. No semantic identity is assigned to the compared constant or pointed-to structure.

## Caller and ABI

A full-image direct-call scan found one `BL`, at `0x160be`, inside the exact 20-byte caller `[0x160bc,0x160d0)`. Its first instruction saves registers and it makes no change to `r0` before the call, so it forwards the incoming pointer in `r0`. The caller tests the returned pointer for zero. Updated the source helper call and `FUN_000160bc` prototype to accept and pass that pointer.

No raw direct callers of `0x160bc` were found. A Thumb-tagged word at image offset `0x204f4` equals `0x160bd` and is recorded only as a reference; registration, invocation, and the outer argument setup remain unverified.

## Validation and limits

- Test-first regression: the focused tests failed on the old helper name and missing caller parameter, then passed after the source/manifest correction; focused tests **3/3 passed**.
- Full repository suite: **41/41 passed**.
- Progress generator: **717/979 (73.24%)**, 262 unnamed. The provisional 75% threshold remains 735 (18 more names at the current denominator).
- Strict tally excluding the 14 `thunk_FUN_########` placeholder labels: **703/979**; the generator's historical classification was not changed.
- Treemap regenerated for 21 modules; source/manifest reconciliation: **979/979**, no duplicate or missing entries and no address/name/size mismatches; `git diff --check` clean.
- Firmware hash unchanged. No extent was added or resized; the adjacent extent census remains provisional at 543 gaps, 29 overlaps, and 33,624 gap bytes.
- Hardware metrics unchanged: 15/38 normal-mode commands live, 259,584/262,144 bytes backed up/hash-verified, and 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message; 75% has not been reached.
