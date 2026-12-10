# Round 146 — fixed word write at `0x1ac14`

## Result

Renamed the existing 14-byte entry at `0x1ac14` to `write_word_0x800_to_0x40000240`.

The pinned firmware image is `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), mapped at zero for this static Thumb analysis. The exact raw bytes are:

```text
4f f0 80 43  4f f4 00 62  c3 f8 40 22  70 47
```

They decode to `MOV.W r3,#0x40000000`, `MOV.W r2,#0x800`, `STR.W r2,[r3,#0x240]`, and `BX lr`. Thus the supported behavior is a 32-bit store of `0x800` to address `0x40000240`, then return. The body is exactly `[0x1ac14,0x1ac22)`; the next cataloged entry begins at `0x1ac22`. The source retains the existing decompiler global expression `_DAT_40000240 = 0x800`; the label describes the observed operation without assigning a peripheral or register-field identity.

## Caller and ABI

A full-image Thumb disassembly found one direct `BL`, at `0x0d19e`, inside the cataloged `configure_sctimer_output_channel` extent `[0x0d140,0x0d1ba)`. The caller loads a value into `r0` before the call, but the callee does not read `r0` or any other incoming argument. Immediately afterward, the caller overwrites `r0` with `0x40004000`; the callee's preserved `r0` is therefore unused. Corrected the source call to the zero-argument ABI.

No claim is made about the hardware meaning of the destination, broader initialization effects, or runtime behavior.

## Validation and limits

- Test-first regression: the focused tests failed against the old manifest/source name and passed after the rename and caller-arity correction; focused result **3/3 passed**.
- Full repository suite: **38/38 passed**.
- Progress generator: **716/979 (73.14%)**, 263 unnamed. The provisional 75% threshold remains 735 (19 more names at the current denominator).
- The generator continues to count 14 `thunk_FUN_########` placeholders; strict named tally excluding those labels is **702/979**.
- Treemap regenerated for 21 modules; manifest/source header reconciliation: **979/979**, no missing/extra headers, duplicates, or address/name/size mismatches; `git diff --check` clean.
- Firmware hash unchanged. No extent was added or resized; the adjacent extent census remains provisional at 543 gaps, 29 overlaps, and 33,624 gap bytes.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. No Photon message: the user's 75% notification threshold has not been reached.
