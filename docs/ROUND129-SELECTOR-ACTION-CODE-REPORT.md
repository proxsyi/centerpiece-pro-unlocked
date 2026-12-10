# Round 129 — Selector action-code report

## Scope

Static/offline analysis only. Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No device interaction or firmware execution.

## Boundary and raw behavior

The previously unnamed entry at `0x66f8` is exactly 488 bytes, `[0x66f8,0x68e0)`. Its raw epilogue at `0x68dc` restores the saved registers and returns. The following 80 bytes, `[0x68e0,0x6930)`, are a literal pool: `0x68e0` resolves to the output buffer at `0x200098ec`; the remaining words point to 19 NUL-terminated action-name strings, including `key_press`, `grave_escape`, `momentary_layer`, `to_layer`, `transparent`, `skin_previous`, `skin_next`, `legend_toggle`, `overlay_previous`, `overlay_next`, `mask_toggle`, `plugin_toggle`, `plugin_next`, `plugin_previous`, `plugin_enter`, `plugin_back`, `profile_select`, `skin_select`, and `overlay_select`. The next cataloged entry begins at `0x6930`.

At entry, raw code requires `r1 == 1`, reads one byte through `r0`, and rejects values above 3. These early exits preserve the incoming `r0` pointer. For an accepted selector, it writes `[selector, 0x44]` to the output buffer, then iterates indices `0..67`. For each, it calls `0x90f0(selector, index)` to obtain the indexed 12-byte binding record. Missing records and unrecognized action names produce a zero pair. Recognized names are translated into two-byte action-code/value pairs. Raw examples include:

- `key_press`: accepts an encoded word whose upper 16 bits are 7 or 12; the output kind is bits 8–15 (OR 3 for the 12 case), and the value is the low byte.
- `grave_escape` → kind 0, value `0x29`; `momentary_layer` → kind 1 plus the record's low byte; `to_layer` → kind 2 plus the low byte.
- `transparent`, `skin_previous`, and `skin_next` use kind `0xff` and values 1, 2, and 3. The other fixed action names use the corresponding immediate code; the selection actions encode the low nibble with `0x10`/`0x20` prefixes.

The raw loop emits 68 pairs after the two-byte header: 138 bytes total (`0x8a`). At `0x676c` the function tail-branches to `0x6c3c` with `r0 = 0x1a`, `r1 = 0x200098ec`, and `r2 = 0x8a`. This supports the local name `build_and_emit_68_action_codes_for_selector`; it does not establish physical-device behavior or equate this path with the separate RPC/protobuf `getKeymap` path documented in `GET-KEYMAP-SERIALIZER.md`.

## Return ABI and callers

The tail branch propagates `0x6c3c`'s `r0`. The raw `0x6c3c` gate-failure path leaves its command argument in `r0`; on the active path it returns the encoded-frame byte count from `0x6c18`. The raw `0x16406` delimiter helper leaves `r2 = 0xc0`, which `0x6c18` forwards as the initial byte-callback state. The source models were corrected to preserve these values: `0x6c18` takes the three live register arguments, `0x6c3c` returns the command or encoded length, and this entry returns that result. Invalid input returns the original buffer pointer in `r0`.

Two direct raw callers were verified:

- `0x7e02` passes a stack byte and length 1 in `r0`/`r1`, iterating selector values 0–3. It compares its loop counter after the call and does not consume the returned `r0`. Its enclosing code is not represented as a source-level caller in the current catalog.
- `0x1616a` passes `r4`/`r6` as `r0`/`r1` from the `0x1a` branch of the validated message handler at `0x160ec`. The common return path sets `r0` to zero, so this caller also discards the entry's result.

The C entry signature was narrowed to the two inputs actually read in `r0`/`r1`; the unused incoming `r2` and preserved-but-ignored `r3` are not modeled as semantic parameters. The raw return is still represented even though both verified callers ignore it.

## Progress and limits

Coverage after this rename is 693/974 named (71.15%), 281 unnamed. At the provisional denominator, 731 names are required for 75%, leaving 38. The last recorded extent sweep still reports 543 gaps and 29 overlaps, so the census remains provisional and 100% is not established. No hardware operations, firmware build, flash, reset, commit, or push were performed.