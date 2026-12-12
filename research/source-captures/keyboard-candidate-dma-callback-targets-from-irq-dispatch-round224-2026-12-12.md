# Candidate DMA IRQ callback target cross-check — Round 224 (2026-12-12)

## Scope and provenance

Read-only candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256:

`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

This traces three forced-Thumb indirect callback sites in candidate `DMA_IRQHandle` back to the two previously bounded direct `DMA_SetCallback` call paths. It is not a complete writer census for callback slots and says nothing about runtime execution or physical behavior.

## IRQ dispatch sites

Manifest extent for `DMA_IRQHandle` is `[0x10220,0x102e8)` (200 bytes). Its table-base load and conditional callback dispatch have these raw bytes / forced-Thumb decodings:

| Address | File bytes | Decoding | Bounded meaning |
|---:|---|---|---|
| `0x10230` | `2d 4e` | `ldr r6,[pc,#180]` → pool `0x102e8` | Loads table base literal |
| `0x102e8` | `00 79 00 20` | word `0x20007900` | Candidate per-instance table base |
| `0x10236` | `56 f8 04 4b` | `ldr.w r4,[r6],#4` | Loads successive slot pointer |
| `0x1028c` | `2f 17` | `cmp r7,#23` | Loop bound is 23 entries |
| `0x1027c` | `25 68` | `ldr r5,[r4,#0]` | Callback pointer from handle start |
| `0x10288` | `a8 47` | `blx r5` | Conditional callback call |
| `0x102a4` | `d4 f8 00 90` | `ldr.w r9,[r4]` | Reloads callback pointer |
| `0x102b6` | `c8 47` | `blx r9` | Conditional callback call |
| `0x102d2` | `d4 f8 00 90` | `ldr.w r9,[r4]` | Reloads callback pointer |
| `0x102e4` | `c8 47` | `blx r9` | Conditional callback call |

The callbacks receive the handle and user-data words from offsets 0 and 4; the three sites have separate conditional event paths. This establishes candidate register/data flow, not confirmed instruction boundaries, table contents, IRQ firing, or invocation.

## Known callback-registration paths

`DMA_SetCallback` is a six-byte candidate function at `[0x1ab50,0x1ab56)`. Its bytes `c0 e9 00 12 70 47` decode as `strd r1,r2,[r0]; bx lr`, storing the incoming callback and user-data words at the handle start.

Two bounded direct callers found in the whole-image forced-Thumb listing are:

1. `0x1af4` (`19 f0 2c f8`), inside `[0x1a50,0x1b26)`: loads candidate callback pointer `0x1cf5` from literal-pool word at `0x1b38` (`f5 1c 00 00`) and calls `DMA_SetCallback`. The caller branches on its incoming value: the nonzero path selects `0x1cf5`; the zero path passes a null callback. `0x1cf5` is the Thumb-tagged entry for cataloged function `0x1cf4`, `dma_callback_give_semaphore_when_r2_nonzero`.
2. `0xdbba` (`0c f0 c9 ff`), inside `[0xdae4,0xde9c)`: loads word `0x18d47` from pool at `0xdce0` (`47 8d 01 00`) and calls `DMA_SetCallback` with the computed handle in `r0` and context in `r2`. `0x18d47` is the Thumb-tagged entry for cataloged handler `0x18d46`, `handle_dma_event_extract_bit_and_notify`.

The two known callback target entries (`0x1cf4`, `0x18d46`) are distinct from INPUTMUX helpers `0x1abf8`, `0x1ac06`, and `0x1ac14`. This is a bounded relationship between known setup calls and the IRQ dispatch load sites. It does not prove either registration path executes or that all callback-slot writes use `DMA_SetCallback`; computed/indirect writers and later slot mutation remain open.

## Verification and limitations

- Added `tests/test_dma_callback_targets_from_irq_dispatch_round224.py`; focused result: **5 passed**.
- The full-image listing used for the Round 223 audit has two direct `BL` decodings to `DMA_SetCallback`, at `0x1af4` and `0xdbba`; this transfer census is candidate forced-Thumb evidence, not proof of valid boundaries or reachability.
- No complete `BLX` target census is claimed. Most whole-image candidate indirect calls remain untraced.
- No Rust/build input changed. No hardware/HID access, reset, write, erase, flash, or parity operation; no staging, commit, or push.

Regression coverage: `tests/test_dma_callback_targets_from_irq_dispatch_round224.py`.
