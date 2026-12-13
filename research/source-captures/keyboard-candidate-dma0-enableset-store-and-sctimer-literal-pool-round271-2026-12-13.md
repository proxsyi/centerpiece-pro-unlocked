# Candidate DMA0 enable-set store and SCTIMER literal-pool boundary — Round 271

## Scope and safety boundary

This is an offline, candidate-static follow-up to the bounded INPUTMUX helper analysis. It traces one direct store in the candidate DMA setup function and resolves forced-Thumb store-looking decodings in the KSCAN/SCTIMER function's in-range literal pool. It is not a whole-image writer census and does not establish runtime reachability, installed-image identity, physical routing, or hardware parity. No USB/HID access, reset, device write, erase, or flash occurred; separate approval remains required for device writes or flashing.

Candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`: 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

| Entry | Half-open manifest span | Span SHA-256 |
|---|---|---|
| `configure_and_start_dma_channel_transfer` | `[0x31e0,0x3260)` | `00db6be51eaca6dbad19231a635615e84c010ff33acc0c3958667979bd8a85cc` |
| `configure_sctimer_channels_for_kscan_adc` | `[0x6154,0x63cc)` | `d6c9dd162002f492da173c5bb0f0d53fc98e141eb3b7ca8d53c3a7d32249572b` |

Regression: `tests/test_inputmux_direct_dma0_enable_and_sctimer_pool_round271.py` pins the image, spans, exact-part header definitions, relevant literal words, disassembly, and bounded branch/pool relationship.

## Direct DMA0 ENABLESET write at `0x31fa`

Candidate bytes at `[0x31e0,0x3260)` decode the following sequence:

```text
31ee: ldr   r1, [pc, ...]  ; pool word 0x3264 = 0x40082000
31f2: ldr   r3, [r1, #32]
31f6: orr.w r3, r3, #2
31fa: str   r3, [r1, #32]
```

The exact LPC5526 definitions identify `0x40082000` as `DMA0_BASE_NS`; `DMA_Type.ENABLESET` is at offset `0x20`, and its bit `n` enables DMA channel `n`. Therefore this bounded candidate store targets `DMA0.ENABLESET` at `0x40082020` and sets bit 1. The exact-part header separately defines 23 DMA channels. This is not the bit-21 enable described in the LPADC acquisition trace and is not `INPUTMUX.DMA0_REQ_ENA_SET` at `0x40006748`.

The same function has a separate helper path: pool word `0x326c` is `0x40006000`, and `0x3210` passes it to helper `0x1ac06` with index 1 and packed value `0x0e000013`. Per the Round 270 helper equation, this computes offset `0xe4` and payload `0x13`; the exact-part INPUTMUX layout identifies `DMA0_ITRIG_INMUX[1]` at offset `0xe4`. Thus this candidate function contains distinct candidate operations: an INPUTMUX DMA trigger-input selection through the indexed helper, and a direct DMA0 enable-set bit-1 store. Neither is a write to the separate request-enable register at `+0x748`.

These are candidate-static byte/dataflow observations only; they do not prove the function executes or that DMA channel 1 is enabled on a device.

## KSCAN/SCTIMER literal-pool disambiguation

The KSCAN/SCTIMER manifest extent includes the literal/data interval `[0x63a4,0x63cc)`. The regression pins all ten little-endian words in that interval and their PC-relative load sites:

| Pool word | Value | Load site(s) |
|---|---:|---|
| `0x63a4` | `0x000233af` | `0x6168` |
| `0x63a8` | `0x40085000` | `0x6186` |
| `0x63ac` | `0x40006000` | `0x6196`, `0x61a0`, `0x61aa` |
| `0x63b0` | `0x200063e4` | `0x636e` |
| `0x63b4` | `0x200063e0` | `0x637c` |
| `0x63b8` | `0x0001e5c0` | `0x6380` |
| `0x63bc` | `0x00005f35` | `0x6382` |
| `0x63c0` | `0xe000e100` | `0x6176` |
| `0x63c4` | `0x200063ec` | `0x61b8` |
| `0x63c8` | `0x200063e8` | `0x61e0` |

The final code instruction before this data interval is `0x63a2: b.n 0x61d8`; the bounded direct branch/call scan over `[0x6154,0x63a4)` found no target inside `[0x63a4,0x63cc)`. Forced-Thumb decoding of pool bytes at `0x63a8`, `0x63ac`, `0x63b0`, and `0x63b4` emits `STR`-looking lines, but those words are independently identified as literal values by the loads above; they are not evidence of executed stores along the bounded direct/fall-through paths. Indirect entry into the interval was not exhaustively audited.

There are actual store instructions at `0x6370` and `0x637e`. In each case, the preceding literal load places `0x200063e4` or `0x200063e0` in `r3`, which is then used as the store base. These candidate pointer values differ from the INPUTMUX literal `0x40006000`. The identity and ownership of those pointed-to words remain unassigned; this note does not infer a structure or runtime effect from their addresses.

The exact-part common header also defines `0x40085000` as non-secure SCT0 base. No SCT0 register semantics are inferred from the remaining `r4`-relative stores in this round.

## Limits and next work

Round 271 resolves one direct DMA0 `ENABLESET` bit-1 store and distinguishes known INPUTMUX helper traffic from that store. It does not audit every store through dynamic register bases, computed aliases, indirect helpers, or callback paths. In particular, pointer roots in `dma_mcux_lpc_configure` and other candidate direct-store functions still need bounded def-use tracing before any broader negative claim is justified.

The ADC0 FIFO0 `INPUTMUX.DMA0_REQ_ENA_SET` bit-21 route remains unresolved. Keep distinct: ADC FIFO DMA enable, DMA0 `ENABLESET` channel bit (including this bit-1 store and the separate channel-21 trace), ADC `TCTRL[6]`, INPUTMUX trigger-input selection, and INPUTMUX request-enable bit 21. No Rust wiring, runtime route, physical scan mapping, USB delivery, protected-tail recovery, or on-device parity claim is added.

Next offline step: continue the bounded direct-store audit by tracing the remaining dynamic base registers in `dma_mcux_lpc_configure`, stopping at any unresolved pointer rather than assigning a peripheral from shape alone.

## Verification record

- Round 271 focused regression: 3/3 passed.
- Final serial `python3 -m unittest discover -s tests`: 450 passed, 0 failed.
- `python3 tools/progress.py`: 1,038/1,038 named definitions, 15/38 live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py`: 21 modules.
- `python3 -m json.tool progress.json` and `git diff --check` passed.
