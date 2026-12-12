# Round 219: candidate PINT callback-table initialization path (2026-12-11)

## Pinned input and boundaries

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The bounded candidate routine at `0x10318` has manifest extent
`[0x10318,0x10378)` (96 bytes); the callback-configuration helper at
`0x10384` is separately bounded as `[0x10384,0x103c6)`.

## Exact pointer-word census and use

A full-image byte-exact scan, including unaligned offsets, finds exactly these
occurrences:

| RAM word | Image offsets | Bounded PC-relative loads |
| --- | --- | --- |
| `0x200079d8` | `0x10378`, `0x103cc` | `LDR r3,[PC,#80]` at `0x10326` resolves to `0x10378`; helper's NE load at `0x10390` resolves to `0x103cc` |
| `0x200079b8` | `0x10380`, `0x103c8` | `LDR r0,[PC,#16]` at `0x1036e` resolves to `0x10380`; helper's EQ load at `0x1038e` resolves to `0x103c8` |

The two earlier pool words are immediately after the `0x10318` manifest span;
objdump can decode those data bytes as plausible halfword instructions when
asked to disassemble beyond the bounded extent. The tested PC-relative loads
resolve to those exact pool addresses, so the words are treated as literals,
not as additional entries. Their matching uses in helper `0x10384` select the
candidate table at `0x200079b8` when `r0 == 0x40004000` and `0x200079d8`
otherwise. The exact-part LPC5526 header identifies `0x40004000` as
`PINT_BASE_NS`; the table allocation, ownership, complete extent and runtime
contents remain unknown.

## Candidate initialization paths

The routine at `0x10318` compares incoming `r0` with `0x40004000`:

- On the equal path, code loads `r0=0x200079b8`, `r1=0`, `r2=32`, then calls
  the bounded byte-fill helper at `0x1ded6`. That helper computes `r0+r2` as
  the end and loops `STRB r1,[r3],#1` until the end. If this path executes, it
  therefore writes zero across 32 bytes beginning at `0x200079b8`.
- On the non-equal path, candidate instructions set `r2=0`, load
  `r3=0x200079d8`, then decode as `STRD r2,r2,[r3]`. The observed instruction
  sequence is pinned, but this note does not claim its architectural memory
  effect: the same-register `STRD` semantics were not independently confirmed.

The conditional clear supports initialization of part of the candidate table
state, but does not prove reset execution, later writers, the complete table
extent, callback registration, interrupt dispatch, or pin mapping. The exact
part also defines secure PINT at `0x50004000`, but the bounded callers below
pass `0x40004000`; no secure-base call is established here.

## Direct-transfer census caveat

The full forced-Thumb whole-image listing contains two decoded `BL` transfers
to `0x10318`:

- `0xc70e`, inside independently cataloged function
  `configure_clocks_usbhs0_and_sctimer` `[0xc620,0xc718)`. Its setup at `0xc70a`
  passes `r0=0x40004000`.
- `0xd0f6`, whose setup at `0xd0f2` also decodes as `r0=0x40004000`, but the
  transfer lies in the manifest gap `[0xd06a,0xd10c)`. Keep it as an unresolved
  candidate decoding, not a confirmed caller/reachable path.

This is a decoded-transfer screen, not a complete caller census or proof of
execution. The byte scan and caller classifications are regression-pinned in
`tests/test_pint_callback_table_init_round219.py`.

## Verification and limits

Focused Round 219 tests: **4/4**. Full Python suite: **332/332**. No Rust/build
inputs changed; Round 215 remains the latest Rust-gate checkpoint. No source or
manifest entry was added or renamed. No device/HID access, reset, write, erase,
flash or parity operation occurred; no staging, commit or push.

This PINT path does not resolve ADC0 FIFO0 DMA request routing, physical scan
pins/channels, USB descriptors, or runtime parity. Continue the computed and
indirect DMA request-writer audit without promoting candidate-static evidence
to Rust hardware behavior.
