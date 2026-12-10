# Round 144 — byte-discriminator wrappers at `0x168ec`, `0x17486`, and `0x174e2`

## Result

Renamed three 14-byte entries to:

- `0x168ec`: `dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x168ec`
- `0x17486`: `dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x17486`
- `0x174e2`: `dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x174e2`

Each raw body saves incoming `r0`, loads the byte at `[r2+8]` into `r3`, calls `0x9b30` with incoming `r0`/`r1`/`r2` and that byte, restores the saved `r0`, and returns. The source signatures and calls now model all three forwarded inputs, the fourth discriminator argument, and the preserved pointer return. No semantic interpretation is assigned to the discriminator byte.

## Entry references and caller limits

The full-image raw scan found exactly three direct calls to `0x9b30`, at `0x168f2`, `0x1748c`, and `0x174e8`. It found no direct `BL` callers for the three wrapper entries. Thumb-tagged words reference them at image offsets `0x25530` (`0x168ed`), `0x25518` (`0x17487`), and `0x25524` (`0x174e3`). These pointer words establish references only; registration and runtime dispatch of these particular wrappers remain unproven.

Each entry ends exactly before its next cataloged entry: `[0x168ec,0x168fa)`, `[0x17486,0x17494)`, and `[0x174e2,0x174f0)`. The source/manifest old-name search returned no hits.

## Validation and limits

- Focused Round 144 tests: 3/3 passed; they check raw instructions, source ABI/return, exact direct-call census, and Thumb-pointer words.
- Full repository suite: 35/35 passed.
- Progress generator: 715/979 (73.03%); 264 unnamed. Provisional 75% threshold is 735, requiring 20 more generator-counted names. Excluding 14 `thunk_FUN_########` placeholders, strict tally is 701/979.
- Treemap generated for 21 modules; manifest/source reconciliation: 979/979, no missing/extra/duplicate entries, name/size mismatches, or source-order errors; `git diff --check` clean.
- Adjacent extent census remains provisional: 543 gaps, 29 overlaps, 33,624 gap bytes.
- Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 live commands, 259,584/262,144 bytes backed up/hash-verified, and 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The full raw function census and denominator remain provisional.
