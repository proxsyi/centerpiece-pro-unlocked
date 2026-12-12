# Round 232 — LPADC registry range argument provenance

Date: 2026-12-12\
Evidence class: candidate-static raw-image words and bounded Thumb disassembly.\
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Scope and safety

Offline inspection only. No HID access, keyboard I/O, reset, write, erase, flash, parity operation, or runtime observation occurred. This capture distinguishes a static callback-pair argument from invocation of the separate operation-table methods.

## Range table and callback pair

The literal used by `invoke_callback_range_and_clamp_status_byte` at `0x139a4` is `0x226bc`. Six little-endian words there are:

| Slot | Value |
|---:|---:|
| 0 | `0x1dfd0` |
| 1 | `0x1dfd0` |
| 2 | `0x1e038` |
| 3 | `0x1e040` |
| 4 | `0x1e1b0` |
| 5 | `0x1e1e8` |

The raw dispatcher indexes adjacent bounds using its input `r0`, walks candidate 8-byte `(callback, argument)` pairs, and when the argument is nonzero calls the callback with that argument in `r0`. The pair at `[0x1e158,0x1e160)` is `(0x0001892f, 0x0001e590)`: a Thumb-tagged pointer to entry `0x1892e` and a pointer-shaped argument equal to the `adc@a0000` row at `0x1e590`. That pair lies inside the half-open range `[0x1e040,0x1e1b0)`, selected by dispatcher argument `3`.

`z_cstart` calls the dispatcher with immediate arguments `0`, `1`, and `2` at the inspected sites; there is no call with argument `3` in this bounded startup body. Therefore the candidate bytes establish range membership and a conditional callback ABI argument, but not invocation of the `0x1892e` pair from those startup calls. This does not exclude a different caller or computed dispatch path.

## Relationship to parser/consumer methods

Registry row `[0x1e590,0x1e5a8)` still points at table-shaped data `0x223b0`, whose first two words target parser `0x1889e` and consumer `0x18a04`. The Round 232 trace does not show `0x1892e` calling either method, nor does it establish their `r0` values. The same-row argument assumption for those table entries remains unresolved. The initializer pair only passes the row to `0x1892e` if its range is dispatched; this is not proof that the parser or consumer receive that row.

## Verification

`tests/test_lpadc_registry_range_provenance_round232.py` pins the image hash, all six bounds, the callback/argument pair, range membership, dispatcher argument loads and indirect call, and the three immediates used at the bounded `z_cstart` callsites. Focused test: **1 passed**.

This narrows static callback argument provenance only. Runtime range dispatch, method-table ABI/ownership, same-row parser/consumer arguments, LPADC record writers, physical channels, USB descriptors, and hardware parity remain open. Device writes/flash require separate user approval.
