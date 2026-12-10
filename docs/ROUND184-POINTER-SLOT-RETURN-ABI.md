# Round 184 — pointer-slot initializer and preserved return

## Findings

Raw Thumb instructions at `0x73ec` show a 12-byte tail-call wrapper `[0x73ec,0x73f8)`, not a 26-byte inline initializer. It loads three words from its literal pool and sets `r3=1`, then branches to `0xb97c`. The literal values, decoded little-endian from image offsets `0x73f8`, `0x73fc`, and `0x7400`, are respectively `0x1671b`, `0x167ff`, and `0x16823`.

The separately bounded 14-byte target `[0xb97c,0xb98a)` loads `0x20007578`, stores incoming `r0:r1` at offsets `0/+4`, `r2` at `+8`, and the low byte of `r3` at `+0xc`, then restores `r4` and returns without changing `r0`. The source model therefore returns `param_1`; the wrapper propagates the first literal (`0x16823`) in `r0`.

The sole raw `BL` to `0x73ec` is at `0x741a`. Its caller immediately overwrites `r0` with `[r4+8]`, so the propagated result is discarded there. No claim is made that the three pointer fields have specific read/write roles or are runtime-dispatched; the field semantics remain open as recorded in the exploratory candidate review.

## Changes and checks

- Corrected `0x73ec` from 26 bytes to 12 and named its literal-loading tail-call behavior.
- Added the independently bounded `0xb97c` helper (14 bytes), source model, manifest row, and regression tests.
- Focused tests: 4/4 passed; full suite at this checkpoint: 192/192.
- Official progress at this checkpoint: 784/1004 (78.09%).
- Firmware image unchanged; static/offline analysis only. No device interaction, build, flash/reset, commit, or push.

Round 185 records the adjacent settings-path tail split and consolidated final verification.
