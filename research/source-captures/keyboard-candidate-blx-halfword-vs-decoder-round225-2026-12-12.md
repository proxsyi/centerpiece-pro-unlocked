# BLX instruction-start census versus halfword signature scan — Round 225 (2026-12-12)

## Scope and pinned input

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

An independent read-only review of Round 223 used a halfword bitmask scan and found 256 BLX-shaped halfwords, rather than the 226 BLX instructions in the forced-Thumb whole-image listing. The two counts use different methods; this capture reconciles them rather than treating the raw halfword result as 30 additional instructions.

## Reproduced methods and results

1. Whole-image instruction listing:

   `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0 <candidate>`

   Parsing decoded instruction starts whose mnemonic is `blx` yields **226** candidate instruction decodings. Operand-register counts are `r3=162`, `r5=20`, `r4=11`, `r6=11`, `r7=8`, `r9=4`, `r8=3`, `r2=3`, `sl=2`, `fp=1`, `sp=1`. These remain forced-Thumb decodings, not validated instruction boundaries or reachable calls.

2. Raw halfword signature screen:

   For each even byte offset, decode a little-endian halfword and test `(halfword & 0xff87) == 0x4780`. This finds **256** candidate halfword signatures. Of them, **226** coincide with an instruction start decoded as `BLX`; the other **30** are inside the second halfword of a forced-Thumb 32-bit instruction. The extra offsets are:

   `0x0b08, 0x13ba, 0x18fa, 0x3326, 0x343e, 0x36d6, 0x4caa, 0x6f6e, 0x772e, 0x7996, 0x88a4, 0x88de, 0x8cb0, 0x8d40, 0x8d52, 0x9566, 0xa286, 0xa2c2, 0xa542, 0xb916, 0xda4e, 0x111fe, 0x125e6, 0x12d6e, 0x14d7c, 0x14dbc, 0x17f84, 0x19010, 0x1ad06, 0x1b484`.

   The first 29 embedded signatures have bytes `f0 47`, which are the second halfword of a 32-bit `stmdb`/`ldmia.w` instruction in this listing; `0x1b484` has bytes `80 47`, embedded in the preceding 32-bit `mov.w` at `0x1b482`. They are not standalone decoded BLX instructions in the linear forced-Thumb listing.

Thus the existing 226 instruction-start count and its 172 single-owner / 52 gap / 2 overlap manifest crosswalk are unchanged. The 256 result is a broader raw halfword-pattern count and must not be added to the decoded-instruction census.

## Independent review scope and limits

The independent reviewer confirmed the candidate hash and the bounded Round 223 callback-table exclusion only as a limited candidate-static result. It counted the 256 raw signatures but did not trace all 256 or all 226 candidate instruction sites: its report explicitly marks **0/256** as exhaustively target-traced. It also noted callback-shaped `BLX r3` decodings at `0x1d1e4` and `0x1d962`, but did not establish their target values. Those sites are follow-up leads, not demonstrated routes to the INPUTMUX helpers.

No evidence here validates instruction boundaries, call reachability, runtime execution, mutable callback-slot contents, computed/indirect target coverage, or physical behavior.

## Verification

- Added `tests/test_blx_halfword_signature_vs_decoder_round225.py`.
- Focused `python3 -m unittest tests.test_blx_halfword_signature_vs_decoder_round225 -v`: **2 passed**.
- No firmware, Rust, or hardware state changed; no hardware/HID access, reset, write, erase, flash, or parity operation; no staging, commit, or push.

Next offline: bound and trace the two independently noticed callback-shaped sites at `0x1d1e4` and `0x1d962`, starting from their manifest extents and actual object/table provenance. Do not count raw embedded halfword patterns as instruction callsites.
