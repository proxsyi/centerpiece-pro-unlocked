# Candidate LPADC command-record selection — Round 204

Date: 2026-12-11

## Evidence boundary

This is candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, pinned to SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The ranges below use the checked-in manifest extents and raw Thumb disassembly. This does not establish that the paths execute, what values the SRAM records hold at runtime, which physical analog inputs those values select, or parity on the keyboard. No device operation occurred.

## Command-slot and record selection

At `0x2368`, `r1` is retained as the mode/count argument (`r6`). Raw code compares it with 9 and branches to `0x2428` when equal:

- The `param_2 == 9` branch calls candidate `LPADC_SetConvCommandConfig` (`0x1a8ce`) for command slots 1, 2, and 3, passing record pointers `0x20000990`, `0x200009b4`, and `0x200009d8` respectively.
- The other branch calls the same API only for command slot 1, passing `0x200009fc`.
- Afterward, the routine computes `param_2 * param_3` for the DMA transfer count. This is separate from which LPADC command records it applies.

The fixed setup routine at `0x1fa4` also applies command slots 1, 2, and 3 from `0x20000990`, `0x200009b4`, and `0x200009d8`; it asks its DMA setup path for 72 transfers. The routine at `0x245c` makes the same three slot/record calls and uses a fixed 72-transfer count. These are distinct code paths, not proof that they execute in sequence or all run at startup.

The candidate API body at `0x1a8ce` reads fields from the supplied config pointer, including a word at offset `+4`, and writes command registers at offsets derived from the command ID. In the exact-part LPC5526 SDK configuration layout, `channelNumber` follows `sampleChannelMode` at offset `+4`; this makes the record field a candidate channel-number input to the API. The pointed-to values and their complete producer/writer set have not been established here. Do not convert these command-slot IDs into physical ADC channel assignments.

## Pinned code extents

All ranges are half-open; hashes cover raw candidate bytes only.

| Range | Manifest name | SHA-256 |
|---|---|---|
| `[0x1fa4,0x2062)` | `initialize_lpadc_with_dma_fixed_channels_and_scale` | `f3a2517116b5d55b3e44f32df3e477922fa4b48aea422aba63b8f99a1aeebe9c` |
| `[0x2368,0x2440)` | `initialize_lpadc_with_dma_and_scale_samples` | `3440069057fb675c4e748de47b3729945f28459c3b36a49fcf0d07b492673c89` |
| `[0x245c,0x24f0)` | `initialize_lpadc_with_dma_and_wait_ready` | `8c5946df268c2d71b63f17dc8ddf53882ba71b72bd85bd1bdf2cec97d77c33ff` |
| `[0x1a8ce,0x1a94a)` | `LPADC_SetConvCommandConfig` | `d57b384e5332c24985b4169980631ba3c79db029be7ebe2b865be7293d0f7a59` |

Regression coverage: `tests/test_lpadc_command_record_selectors_round204.py` pins the image hash, branch decision, command IDs, literal-pool record pointers, and corresponding call sites. It is disassembly/data characterization, not execution of the reconstructed C or target firmware.

## Remaining unknowns

- Which routines populate or later mutate the command records at `0x20000990`, `0x200009b4`, `0x200009d8`, and `0x200009fc`, and what values survive to these calls.
- Whether the `+4` field is constant or selected dynamically on the live path.
- Whether the command slots/configurations correspond to scanner acquisition, calibration, or another mode at runtime.
- Physical LPADC input pins, sensor routing, and key ordering.

Do not implement board pin/channel configuration from these static command IDs alone. Continue with bounded producer/writer analysis and board-specific evidence; no hardware write or flash without separate approval.
