# Round 274 — bounds for five halfword-indexed scaled stores

**Date:** 2026-12-13

**Scope:** Offline, candidate-static analysis only. No firmware behavior changed and no device or hardware was accessed.

## Pinned candidate and code extents

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Forced-Thumb disassembly was taken over each complete manifest extent below; each extent was checked against its raw bytes and `MANIFEST.csv`.

| Function | Half-open extent | Size | Span SHA-256 | Store site | Added constant |
|---|---:|---:|---|---:|---:|
| `DMA_Init` | `[0x1007c,0x100bc)` | 64 | `9b3d3a05a20b2b5842de3d2c260e3da2264fab5f1ffc07bf3bb389f751262b45` | `0x1009c` | `0x88` |
| `DMA_Deinit` | `[0x100c8,0x100f2)` | 42 | `3e62f55d97f7fe1fe11fcce94c9c28166333329ee4b1a6db764982c572f72a13` | `0x100ec` | `0x90` |
| `enable_clock_bit_and_reset_peripheral_by_index` | `[0x102ec,0x10310)` | 36 | `7419822b1d2e100cf7cdd4d9e1ff8d175d92ed811ba8f33cc675fe2279ece4ef` | `0x10302` | `0x88` |
| `FLEXCOMM_Init` | `[0x10790,0x10804)` | 116 | `ef04d68ee8df053a188c22b4c148d6a482004e688be81654747d9cc6de8da810` | `0x107b0` | `0x88` |
| `enable_clock_reset_peripheral_and_configure_descriptor_by_region` | `[0xba14,0xba5a)` | 70 | `53f8e8e5f8f19848df0fb543d68454d2c0491f02b3b911b661bd1932c5d04ed1` | `0xba34` | `0x88` |

## Bounded address arithmetic

Each selected sequence loads a halfword (`LDRH`), shifts that value right by 8 (`LSRS #8`), adds `0x88` or `0x90`, loads base `0x40000000` into `r2`, then stores through `[r2, r3, LSL #2]`. The loaded value's high byte therefore supplies a candidate index in `0..255`; no narrower table-value range is assumed. The candidate-static effective-address formula for these instructions is:

```text
address = 0x40000000 + 4 * (halfword[15:8] + added_constant)
```

For the four `+0x88` sites, the inclusive computed bounds are `0x40000220..0x4000061c`. For the `+0x90` site, they are `0x40000240..0x4000063c`.

The exact-part LPC5526 header defines `SYSCON_BASE_NS` as `0x40000000`. `INPUTMUX_BASE_NS` is `0x40006000`, and `INPUTMUX.DMA0_REQ_ENA_SET` is at offset `0x748`, i.e. absolute address `0x40006748`. Both computed intervals end below that address. Thus **these five selected store instructions cannot target `INPUTMUX.DMA0_REQ_ENA_SET`**, for any 16-bit value loaded by their respective `LDRH` instructions.

## Limits and remaining work

- This clears only the five named instructions and their bounded halfword-derived address formulas; it is not an exhaustive DMA/INPUTMUX writer census.
- The selected table entries, caller inputs, function reachability, runtime values, and MMIO effects were not established. Forced-Thumb disassembly is treated as candidate-static evidence bounded by each manifest extent.
- Other arithmetic constructions, byte/word-indexed stores, direct/indirect helpers, and callback paths remain open. The candidate's effective ADC0 FIFO0 request-enable route is still unresolved.
- No USB/HID access, reset, write, erase, flash, or parity operation occurred. Separate approval remains required before any device write or flash.

Regression: `tests/test_syscon_dynamic_writer_bounds_round274.py`.
