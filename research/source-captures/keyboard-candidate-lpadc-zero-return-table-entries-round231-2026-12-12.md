# Round 231 — candidate table-shaped references to two zero-return leaves

Date: 2026-12-12\
Evidence class: candidate-static raw-image words and bounded forced-Thumb decode.\
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
Size: 153,296 bytes\
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Scope and safety

Offline inspection only. No HID access, keyboard I/O, reset, write, erase, flash, parity operation, or runtime observation occurred. This capture follows up candidate table-shaped data associated with the Round 230 `adc@a0000` registry-row lead. It does not establish a table ABI, dispatcher, ownership, invocation, or runtime state.

## Raw pointer and instruction evidence

The candidate row at `[0x1e590,0x1e5a8)` contains `0x223b0` at `+8` (Round 230). At image offset `0x1e598`, that pointer is stored as little-endian `b0 23 02 00`. Two further pointer-shaped words in data beginning at `0x223b0` are:

| Image offset | Stored Thumb-tagged word | Cleared entry address | Candidate extent |
|---:|---:|---:|---|
| `0x223bc` | `0x00018c03` | `0x18c02` | `[0x18c02,0x18c06)` |
| `0x223c0` | `0x00018ca5` | `0x18ca4` | `[0x18ca4,0x18ca8)` |

At both target addresses the pinned bytes are `00 20 70 47`. Forced-Thumb disassembly yields exactly:

```text
18c02: 2000    movs r0, #0
18c04: 4770    bx   lr

18ca4: 2000    movs r0, #0
18ca6: 4770    bx   lr
```

The adjacent cataloged entries begin at `0x18c06` and `0x18ca8`, respectively. The two four-byte entries are now recorded in `MANIFEST.csv` and represented in `src/module_00018000_00019fff.c` as `return_zero_0x18c02` and `return_zero_0x18ca4` with `raw-reconstructed` status. This describes the decoded instruction behavior only; it does not prove either entry is called.

## Limits and next work

The literal/table-shaped data contains additional words beyond these two entries. This bounded result does not infer the total table length, slot meanings, a call path, or runtime execution. In particular, the table-shaped values do not establish that either zero-return leaf is invoked by the ADC registry or that the parser and consumer receive the same row. Continue static dispatch/argument provenance and computed, bulk, DMA, and indirect LPADC writer audits. Do not translate unverified routes or slot meanings into Rust, and keep candidate-static, live-observation, and hardware-parity evidence separate.

## Verification

The Round 231 regression `tests/test_lpadc_table_zero_return_entries_round231.py` pins the candidate hash, the row's table pointer, both pointer words, target bytes, forced-Thumb instructions, and exact four-byte manifest/source entries. The test-first run failed on the two absent manifest/source entries as expected; after adding the catalog entries, the focused test passed **3/3**. Full-suite and repository checks are recorded in the build log after completion.

No device operation, reset, write, erase, flash, or parity test. No staging, commit, or push.
