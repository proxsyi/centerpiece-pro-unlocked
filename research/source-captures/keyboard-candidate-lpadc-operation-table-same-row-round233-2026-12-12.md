# Round 233 — LPADC operation-table same-row call trace

Date: 2026-12-12\
Evidence class: candidate-static raw-image words and bounded forced-Thumb disassembly.\
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Scope and safety

Offline inspection only. No HID access, keyboard I/O, reset, write, erase, flash, parity operation, or runtime observation occurred.

## Registry row and operation table

The candidate row `[0x1e590,0x1e5a8)` contains words `(0x23add, 0x22358, 0x223b0, 0x20001464, 0x200002e0, 0)`. Its operation-table pointer at `+8` is `0x223b0`; the first two table words are Thumb pointers `0x1889f` and `0x18a05`, targeting entries `0x1889e` (parser) and `0x18a04` (consumer), respectively.

## Bounded dispatch at `0x1858`

In candidate code `[0x1858,0x18e8)`, entry code preserves incoming `r0` in `r5`. At `0x1866` it loads the table pointer from `[r0+8]`, then at `0x186a` loads slot `+4` and invokes it with `BLX r3` at `0x186c`. The second callsite loads the same table pointer from `[r5+8]` at `0x18c0`, moves the preserved row `r5` back to `r0` at `0x18ca`, loads slot `+0` at `0x18ce`, and invokes it with `BLX r4` at `0x18d4` on the bounded path reaching that site. Thus both operation-table entries receive the same dispatcher input row in `r0`; the order is slot 1 then slot 0. The second call is control-flow conditional.

This establishes the same-row argument relationship **within this dispatcher**, not that it receives ADC registry row `0x1e590`. The previously bounded direct callers of `0x1858` are PWM methods with array-derived `r0`; no inspected evidence ties those calls to `0x1e590`. Round 232's initializer pair and range still do not establish runtime dispatch; inspected `z_cstart` calls ranges 0–2, not 3. Computed/indirect callers and runtime execution remain open.

If a caller passes row `0x1e590`, this path conditionally invokes consumer `0x18a04` and parser `0x1889e` with that same row. Only then do Round 230's candidate object/base calculations apply. No live LPADC values, complete writer set, or physical channel mapping follows from this static trace.

## Verification

`tests/test_lpadc_operation_table_same_row_round233.py` pins the candidate hash, registry/table words, and ordered Thumb instructions establishing input-row preservation and slot offsets. Focused test: **1 passed**.

Capture/test do not prove a caller passes the ADC row, method-table runtime ownership, execution, or hardware parity. Device writes and flash require separate approval.
