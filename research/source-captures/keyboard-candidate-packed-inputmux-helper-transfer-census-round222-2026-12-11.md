# Candidate packed INPUTMUX-helper entry census — Round 222 (2026-12-11)

## Scope and provenance

Read-only analysis of candidate firmware `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256:

`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

This bounded follow-up checks exact stored helper-pointer forms and whole-image direct transfer decodings to the three packed/fixed MMIO helpers previously cross-referenced in Round 211. Forced-Thumb decodings remain candidate-static, not proof that every decoded transfer is a valid instruction boundary or reachable caller.

## Exact stored helper-pointer words

A whole-image scan at every byte offset found no occurrences for any untagged entry or Thumb-tagged pointer below:

| Entry | Value | Little-endian bytes | Matching file offsets |
|---|---:|---|---|
| helper `0x1abf8` | `0x0001abf8` | `f8 ab 01 00` | none |
| helper `0x1abf8` | `0x0001abf9` | `f9 ab 01 00` | none |
| helper `0x1ac06` | `0x0001ac06` | `06 ac 01 00` | none |
| helper `0x1ac06` | `0x0001ac07` | `07 ac 01 00` | none |
| helper `0x1ac14` | `0x0001ac14` | `14 ac 01 00` | none |
| helper `0x1ac14` | `0x0001ac15` | `15 ac 01 00` | none |

## Whole-image direct-transfer decodings

Using `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0`, the scan found eleven decodings whose direct target is one of the three helpers. All are `BL`; no unconditional `B`, `B.N`, or `B.W` transfer decoding to these helpers was found. The `file bytes` column is the actual candidate byte order; `objdump fields` preserves objdump's displayed Thumb halfword grouping and is not a byte-order reconstruction.

| Address | File bytes | Objdump fields / transfer | Target | Containing bounded extent |
|---:|---|---|---:|---|
| `0x3206` | `17 f0 f7 fc` | `f017 fcf7  bl 0x1abf8` | `0x1abf8` | `[0x31e0,0x3260)` `configure_and_start_dma_channel_transfer` |
| `0x3210` | `17 f0 f9 fc` | `f017 fcf9  bl 0x1ac06` | `0x1ac06` | `[0x31e0,0x3260)` `configure_and_start_dma_channel_transfer` |
| `0x6198` | `14 f0 2e fd` | `f014 fd2e  bl 0x1abf8` | `0x1abf8` | `[0x6154,0x63cc)` `configure_sctimer_channels_for_kscan_adc` |
| `0x61a2` | `14 f0 30 fd` | `f014 fd30  bl 0x1ac06` | `0x1ac06` | `[0x6154,0x63cc)` `configure_sctimer_channels_for_kscan_adc` |
| `0x61ac` | `14 f0 2b fd` | `f014 fd2b  bl 0x1ac06` | `0x1ac06` | `[0x6154,0x63cc)` `configure_sctimer_channels_for_kscan_adc` |
| `0xd18c` | `0d f0 34 fd` | `f00d fd34  bl 0x1abf8` | `0x1abf8` | `[0xd140,0xd1ba)` `configure_sctimer_output_channel` |
| `0xd198` | `0d f0 35 fd` | `f00d fd35  bl 0x1ac06` | `0x1ac06` | `[0xd140,0xd1ba)` `configure_sctimer_output_channel` |
| `0xd19e` | `0d f0 39 fd` | `f00d fd39  bl 0x1ac14` | `0x1ac14` | `[0xd140,0xd1ba)` `configure_sctimer_output_channel` |
| `0xd9c0` | `0d f0 1a f9` | `f00d f91a  bl 0x1abf8` | `0x1abf8` | `[0xd998,0xd9e2)` `initialize_dma_driver_state_arrays_and_return_zero` |
| `0xdd52` | `0c f0 58 ff` | `f00c ff58  bl 0x1ac06` | `0x1ac06` | `[0xdae4,0xde9c)` `dma_mcux_lpc_configure` |
| `0xdd64` | `0c f0 4f ff` | `f00c ff4f  bl 0x1ac06` | `0x1ac06` | `[0xdae4,0xde9c)` `dma_mcux_lpc_configure` |

The eleven direct `BL` sites were already enumerated and bounded in Round 211. This round adds the negative unconditional-tail-transfer screen and exact entry-word screen; it does not change the earlier caller-specific register-flow interpretations.

## Limits and next verification

No exact 32-bit helper-pointer word or direct unconditional branch transfer was found. This does not exclude relative/split table entries, computed helper addresses, register-indirect dispatch, pointers populated in RAM, additional callsites hidden by invalid forced-Thumb boundaries, or runtime behavior. It is not a complete MMIO writer census and does not resolve ADC0 FIFO0 request-enable routing.

Next offline step: inventory indirect `BLX` sites and trace the candidate register/table provenance that could reach these helpers, then bound each resulting base, index, offset, and payload independently. Keep effective routing, board pin/channel mapping, and runtime execution unresolved absent direct evidence.

## Verification and safety

- Focused `python3 -m unittest tests.test_dma_packed_helper_transfer_census_round222 -v`: **2 passed**.
- Full `python3 -m unittest discover -s tests`: **337 passed, 0 failed**.
- Candidate bytes, Rust source, manifest, and Rust build inputs unchanged.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no staging, commit, or push.

Regression coverage: `tests/test_dma_packed_helper_transfer_census_round222.py`.