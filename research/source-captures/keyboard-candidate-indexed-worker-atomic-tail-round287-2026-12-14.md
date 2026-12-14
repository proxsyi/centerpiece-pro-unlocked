# Round 287 — candidate indexed worker setup atomic tail

## Scope and identity

Offline analysis only. Candidate file: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Disassembly used `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0`; addresses below are file-offset addresses in forced-Thumb decoding, not proof of instruction execution.

## Raw setup extent

Candidate bytes `[0x13a54,0x13ab8)` are 100 bytes, SHA-256 `ee017c3cb6c4b13630312aae1ba8f03b6974ffe0e5d386eee69b7b748c43f54a`. This corrects the prior 82-byte manifest bound, which stopped before the function's final instructions. The bounded sequence is:

```text
0x13a8a BL 0x13c48
0x13aa0 STR r3,[r5,#4]
0x13aa4 STR r6,[r5,#12]
0x13aa6 LDAEX r1,[r3]
0x13aaa ADDS r1,#1
0x13aac STLEX r2,r1,[r3]
0x13ab0 CMP r2,#0
0x13ab2 BNE 0x13aa6
0x13ab4 ADD sp,#24
0x13ab6 POP {r4,r5,r6,pc}
```

The literal pool begins at `0x13ab8`, outside the function extent:

| Address | Word |
|---|---:|
| `0x13ab8` | `0x20005038` |
| `0x13abc` | `0x20007d10` |
| `0x13ac0` | `0x2000df18` |
| `0x13ac4` | `0x0001d3cd` |
| `0x13ac8` | `0x2000d718` |
| `0x13acc` | `0x20007d0c` |

At the bounded instruction level, the loop attempts an exclusive increment of the word addressed by literal `0x20007d0c`, retrying if `STLEX` reports failure. The semantic role of that word is not established here.

## Bounded direct caller and distinct field

A forced-Thumb direct-`BL` scan of the candidate image finds one decoded caller of `0x13a54`, at `0x13b78` in `z_cstart` `[0x13ad0,0x13ba2)`. In this caller, `r4` is set to zero at `0x13ae0` and passed in `r0` at `0x13b76`. Under this bounded call setup, the callee's literal-backed base for `r5` is `0x20007d10`; its `[r5,#4]` store therefore targets `0x20007d14`, not the indexed slot cells `0x20000d04` or `0x20000f84` discussed in Round 286.

This is candidate-static call/dataflow evidence only. It does not prove the caller executes, the atomic operation succeeds, the target word's runtime value/meaning, or the completeness of indirect/computed callers or writers. The distinction between this thread record and indexed slot cells is conditional on the bounded base/index model.

## Reproduction and regression

The exact candidate image, function extent/hash, disassembly instructions, literal values, direct caller argument setup, and manifest/source extent are pinned by `tests/test_indexed_worker_thread_atomic_tail_round287.py`. The catalog entry is `setup_indexed_worker_thread`, now 100 bytes and `raw-reconstructed` in `MANIFEST.csv` and `src/module_00012000_00013fff.c`.

No hardware access, USB/HID operation, reset, write, erase, flash, or parity test occurred. Separate approval remains required before any device write or flash.