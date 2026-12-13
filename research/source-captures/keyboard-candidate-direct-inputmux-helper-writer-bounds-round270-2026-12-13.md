# Candidate direct INPUTMUX helper writer bounds — Round 270

**Scope:** offline candidate-static analysis of forced-Thumb direct calls to one indexed MMIO helper. No USB/HID access, reset, device write, erase, flash, runtime observation, or hardware parity test occurred.

## Pinned artifact and code spans

Candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` is 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The regression pins these manifest extents and span hashes:

| Entry | Half-open span | SHA-256 |
|---|---|---|
| `configure_and_start_dma_channel_transfer` | `[0x31e0,0x3260)` | `00db6be51eaca6dbad19231a635615e84c010ff33acc0c3958667979bd8a85cc` |
| `configure_sctimer_channels_for_kscan_adc` | `[0x6154,0x63cc)` | `d6c9dd162002f492da173c5bb0f0d53fc98e141eb3b7ca8d53c3a7d32249572b` |
| `configure_sctimer_output_channel` | `[0xd140,0xd1ba)` | `5201c74de19c1215174024f3d858abff08c9b9b936d385ccced5afa7c80bd492` |
| `store_masked_low20_value_with_high12_byte_offset_at_indexed_word` | `[0x1ac06,0x1ac14)` | `694e3c0eb2d04ad8cc2c4cd35eaa6bd956b13c2c810b7eb93cbdbcbdb89f3a09` |
| `dma_mcux_lpc_configure` | `[0xdae4,0xde9c)` | `a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90` |

The exact-part LPC5526 header gives `INPUTMUX_BASE_NS=0x40006000`, secure `INPUTMUX_BASE=0x50006000`, and `DMA0_REQ_ENA_SET` offset `0x748` (`0x40006748` non-secure). The two base aliases differ by `0x10000000`.

## Helper equation and callsite census

Raw helper instructions at `0x1ac06..0x1ac14` extract payload bits 0..19 from `r2`, add `4*r1` to base `r0`, shift the packed word right 20 bits, then store the payload at `[adjusted_base + shifted_value]`. Thus:

`effective_address = base + 4*index + (packed_value >> 20)`

`stored_payload = packed_value & 0x000fffff`

The forced-Thumb helper listing is:

```text
1ac06: ubfx r3, r2, #0, #20
1ac0a: add.w r0, r0, r1, lsl #2
1ac0e: lsrs r2, r2, #20
1ac10: str r3, [r0, r2]
1ac12: bx lr
```

The dynamic path's bounded loop evidence is `dc82 mov sl,r1` (preceded by the
sole `r1` write in `[0xdbec,0xdc04)`, `dbec movs r1,#0`), `dc84 ldrb r0,[r3,#13]`,
`dc86 uxtb r2,sl`, `dc8a cmp r2,r0`, `dc8c bcc 0xdcaa`, `dcc8 add.w ip,sl,#1`,
`dcce mov sl,ip`, and `dcd0 b 0xdc86`. This bounds the first call's index to
`0..254`. At `dd52`, `r0` is loaded from literal `0xdeb0` (`0x40006000`), `r1`
is `sl`, and `r2` is loaded from `[r3,#4]` then incremented by `r9`. At `dd64`,
`r0` uses the same base literal, `r2` is loaded from `[r3,#8]` and incremented
by `sl`, while `r1` is `ubfx` bits 5..11 of the halfword at `[r5,#2]`. These
latter field-derived indices are at most 127. For either call, any 32-bit `r2`
value shifted right by 20 yields at most `0xfff`; no stronger bound on those
packed words is asserted.

A full forced-Thumb image listing decodes six direct `BL` callsites to this helper: `0x3210`, `0x61a2`, `0x61ac`, `0xd198`, `0xdd52`, and `0xdd64`. The pinned non-secure base and call operands show:

- `0x3210`: base `0x40006000`, index 1, packed `0x0e000013` → address `0x400060e4`, payload `0x13`.
- `0x61a2` / `0x61ac`: base `0x40006000`, indices 1 / 2, packed payloads 16 / 13 → addresses `0x40006004` / `0x40006008`.
- `0xd198`: the source index is a byte (`0..255` conservatively); packed offset is `0xc0` after the candidate input is checked against 64. Maximum address is `0x40006000 + 0xc0 + 4*255 = 0x400064bc`, below `DMA0_REQ_ENA_SET` at `0x40006748`.
- `0xdd52`: index `sl` starts at zero and the byte count at context `+13` bounds it to `0..254`; the packed high-12-bit byte offset is at most `0xfff`. Maximum address is `0x40006000 + 4*254 + 0xfff = 0x400073f7`.
- `0xdd64`: index is a 7-bit field (`0..127`); with the same maximum packed offset, maximum address is `0x40006000 + 4*127 + 0xfff = 0x400071fb`.

The two dynamic address bounds extend beyond the non-secure request-register address, so this does **not** exclude a write to that register. But this helper stores only payload bits 0..19; a call through it cannot set `DMA0_REQ_ENA_SET` bit 21, regardless of the selected destination. It therefore does not establish the ADC0 FIFO0 request route.

## Limits

The six-call count is a forced-Thumb direct-`BL` decoding census, not proof of six reachable instruction boundaries or a complete caller census. Indirect calls, separate writers that bypass this helper, dynamically computed/aliased bases, and runtime mutation remain open. The candidate data record at `0x1e218` points to context-like record `0x223d8`; words at `0x223dc` and `0x223e0` are zero. Conditionally, if `r3` at `0xdae4` points to `0x223d8`, guards at `0xdc7a`/`0xdc7e` take the `-6` return path before the dynamic helper calls. Neither the static pointer relationship nor this conditional guard proves that the function receives that record or is invoked; effective runtime routing remains unproved.

The image-hash/span-pinned regression is `tests/test_inputmux_direct_writer_bounds_round270.py`; focused result: 6/6 passed. Full repository tests and regenerated progress are recorded in the Round 270 build log after final verification.
