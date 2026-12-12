# Round 218: candidate PINT callback-slot path (2026-12-11)

## Scope and pinned input

Trace candidate helper `configure_gpio_pin_interrupt_trigger_and_callback`
`[0x10384,0x103c6)` and the two direct transfer sites from the Round 216
whole-image forced-Thumb scan. Candidate image:

- `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Literal-pool resolution

The helper compares `r0` with `0x40004000`. The `IT EQ` selects the literal
load at `0x1038e`; the non-equal path uses `0x10390`. For a Thumb literal load,
`Align(instruction_address + 4, 4) + 0x38` resolves these to image offsets
`0x103c8` and `0x103cc`. Exact little-endian reads are:

| Load | Pool offset | Word | Candidate effect |
| --- | ---: | ---: | --- |
| `LDR{EQ} r5,[PC,#56]` at `0x1038e` | `0x103c8` | `0x200079b8` | selected when `r0 == 0x40004000` |
| `LDR{NE} r5,[PC,#56]` at `0x10390` | `0x103cc` | `0x200079d8` | selected otherwise |

The exact-part LPC5526 SDK defines `PINT_BASE_NS` as `0x40004000` and
`PINT_BASE` as `0x50004000` in `cmsis/LPC5526_COMMON.h`. Its `PINT_Type`
register layout in `cmsis/periph/PERI_PINT.h` maps offsets 0, 8, 12, 20, 24,
28 and 32 to `ISEL`, `SIENR`, `CIENR`, `SIENF`, `CIENF`, `RISE` and `FALL`,
respectively. The candidate helper's raw loads/stores use those offsets. The
comparison therefore selects candidate RAM table `0x200079b8` for
`PINT_BASE_NS`; `0x200079d8` is selected for any other base. Although the exact
part also defines secure PINT base `0x50004000`, no observed callsite in this
bounded trace passes it to the helper. The table ownership, complete extent,
initialization, and runtime contents remain unverified.

## Direct-call operand trace

- In the separately bounded candidate entry `[0xd140,0xd1ba)`, `BL 0x10384` at
  `0xd1ac` follows setup of `r0=0x40004000`, `r1=r4`, `r2=r6`, `r3=0`.
- In candidate entry `[0xd1c8,0xd1f2)`, tail `B.W 0x10384` at `0xd1ec` follows
  `r0=0x40004000`, a table-derived `r1`, `r2=0`, and `r3=0`.
- Helper instruction `STR.W r3,[r5,r1,LSL #2]` at `0x1039c` stores the incoming
  `r3` value to the selected candidate table at index `r1`. Thus these two
  observed direct paths store zero at their computed table slots if reached.
  This does not prove that either path executes or that other indirect callers
  do not install nonzero values.

## Verification and limits

`tests/test_pint_callback_table_round218.py` pins the image hash, literal-load
addresses/values, helper instructions, caller setup and exact-part SDK mapping.
Focused tests: **3/3**. Full Python suite: **328/328**. No Rust/build inputs
changed; Round 215 remains the latest Rust-gate checkpoint.

This is candidate-static evidence only. It does not map any physical board pin,
prove PINT callback registration or invocation, establish runtime table values,
resolve ADC0 FIFO0 DMA routing, or justify Rust hardware configuration. No
HID/device access, reset, write, erase, flash, or parity operation occurred.
