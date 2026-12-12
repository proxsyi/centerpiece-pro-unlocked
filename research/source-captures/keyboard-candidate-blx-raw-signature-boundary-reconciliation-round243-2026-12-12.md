# BLX halfword-signature versus instruction-start census — Round 243 (2026-12-12)

## Scope and image

Independent offline reconciliation of the 256 halfword signatures reported by a
bounded target-provenance audit against the repository's earlier whole-image
forced-Thumb `objdump` count of 226 decoded `BLX` lines. Candidate image:
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Two distinct counts

Scanning every halfword-aligned image offset with
`(halfword & 0xff87) == 0x4780` yields **256 raw candidate signatures**:

| Rm | Count | Rm | Count |
|---:|---:|---:|---:|
| r0 | 1 | r8 | 3 |
| r2 | 3 | r9 | 4 |
| r3 | 162 | r10/sl | 2 |
| r4 | 11 | r11/fp | 1 |
| r5 | 20 | r13/sp | 1 |
| r6 | 11 | r14/lr | 29 |
| r7 | 8 | | |

The whole-image forced-Thumb `arm-none-eabi-objdump -D -b binary -m arm -M
force-thumb --adjust-vma=0` output contains **226 decoded `BLX` instruction
lines**, matching the existing Round 223/236 distribution: `r3=162`, `r5=20`,
`r4=11`, `r6=11`, `r7=8`, `r9=4`, `r8=3`, `r2=3`, `sl=2`, `fp=1`, `sp=1`.
The difference is exactly **30** raw halfword signatures: 29 `r14/lr` values
`0x47f0` and one `r0` value `0x4780`.

All 30 difference sites were checked against the sequential disassembly. Each
is the second halfword of a decoded 32-bit Thumb instruction, not a separate
instruction start. For example, `0x0b08` is the second halfword of the 32-bit
`0x0b06: e92d 47f0` register-save instruction; `0x1b484` is the second
halfword of `0x1b482: f04f 4780` (`mov.w r7, #0x40000000`). The image-pinned
regression asserts the complete 30-address set and verifies the preceding
four-byte instruction encoding for each.

Thus the earlier **226** is reproduced as the forced-Thumb disassembler's
instruction-start `BLX` output; **256** is the broader raw halfword signature
count, which includes 30 embedded second halves. Neither count alone proves
all decoded instruction boundaries valid, reachable, or executed.

## Helper-address checks and Round 223 verdict

A byte-by-byte scan finds no exact little-endian 32-bit occurrences of
`0x1abf8`, `0x1abf9`, `0x1ac06`, `0x1ac07`, `0x1ac14`, or `0x1ac15`. The three
candidate helper bodies independently disassemble as:

- `0x1abf8`: load base `0x40000000`, load `0x800`, store at base `+0x220`, return.
- `0x1ac06`: extract low 20 bits of `r2`, form `r0 + (r1 << 2)`, shift `r2`
  right 20, store the extracted value at the indexed address, return.
- `0x1ac14`: load base `0x40000000`, load `0x800`, store at base `+0x240`, return.

These raw helper bodies and the six exact-word absence checks are pinned in
`tests/test_blx_raw_signature_boundary_reconciliation_round243.py`.

The original Round 223 bounded result remains supported **only within its stated
scope**: its 12 indirect calls through the referenced callback object resolve to
`0x19066`, `0x1915a`, or `0x1916c`, not these three helper addresses, and its
five bounded direct-helper caller extents contain no forced-Thumb `BLX` line.
This does not extend that local exclusion to all 226 decoded sites or all
computed/indirect routes. A separate bounded audit reported no exhaustive
per-site trace (**0/256 signatures exhaustively traced**); no complete negative
census or global no-route conclusion is established.

## Regression and limits

`tests/test_blx_raw_signature_boundary_reconciliation_round243.py` pins the
image size/hash, raw signature counts by register, disassembler counts by
operand, the full extra-signature address set, their containing 32-bit
instructions, the helper bytes, and the exact-word scans. It is candidate-static
characterization, not a complete target-provenance census or hardware evidence.

No source/manifest or Rust behavior changed. No USB/HID access, reset, write,
erase, flash, or parity operation occurred.
