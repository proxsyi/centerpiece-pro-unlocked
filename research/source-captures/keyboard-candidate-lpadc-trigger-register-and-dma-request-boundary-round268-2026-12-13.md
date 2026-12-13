# Candidate LPADC trigger register and DMA request boundary — Round 268

**Scope:** read-only, candidate-static analysis. No USB/HID access, reset, device write, erase, flash, or runtime observation occurred.

## Pinned artifact and bounded code

- Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Length: 153,296 bytes
- SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Exact candidate spans checked:

| Entry | Half-open span | Length | SHA-256 |
|---|---:|---:|---|
| `initialize_lpadc_with_dma_fixed_channels_and_scale` | `[0x1fa4,0x2062)` | 190 | `f3a2517116b5d55b3e44f32df3e477922fa4b48aea422aba63b8f99a1aeebe9c` |
| `configure_indexed_trigger_from_mask` | `[0x15e2c,0x15e84)` | 88 | `c2790160d5588cf68149c609392e9252b4a6cdcd9ebde249815a22b17b5fb228` |
| `LPADC_SetConvTriggerConfig` | `[0x1a87c,0x1a8be)` | 66 | `3a2b4f5204aab96e76af3bd63c5a7f7253b7d79a7637ad33e626c05814fa84de` |
| `configure_dma_ping_pong_transfer_with_callback` | `[0x1a50,0x1b26)` | 214 | `bf9768197ec5af83b3dfb0a1ee156e3e4b96129d32384e1db9c12cf4407a8912` |

## Candidate caller register flow

At `0x1fa4`, the routine uses ADC0 base `0x400a0000` (literal at `0x2064`). It writes watermark value `0x00020000` to ADC0 `+0xe0`, then sets bit 0 at ADC0 `+0x1c`. The exact-part `PERI_ADC.h` identifies those as FIFO-control watermark level 2 and FIFO0 watermark-DMA enable, respectively.

The same routine sets up a 72-transfer DMA operation: at `0x1ffa` it sets `r0=72`; at `0x1ffe` it loads `r1` from literal `0x2074`, whose little-endian value is `0x20005430`; `r2=0` and `r3=1` are established at `0x1fee`/`0x1ff0`; and `0x2002` calls `0x1a50`.

Inside `0x1a50`, the DMA base is loaded from literal `0x1b28` (`0x40082000`). At `0x1ad2`/`0x1ad6`/`0x1ade`, the code reads DMA base `+0x20`, ORs `0x00200000`, and writes it back. The exact-part `PERI_DMA.h` identifies this address as common `ENABLESET`, where bit `n` enables DMA channel `n`. The following `DMA_CreateHandle` call at `0x1ae0` has `r0=0x20005560` (handle storage from literal `0x1b34`), `r1=0x40082000` (DMA0 base preserved in `r7`), and `r2=21` (channel index). This is DMA channel enable/configuration, not a write to the INPUTMUX request-enable register.

Immediately after the `0x1a50` call, `0x1fa4` calls `0x15e2c` at `0x200e` with `r0=ADC0 base`, `r1=1`, `r2=0`, and `r3=0`. In the helper, `RBIT`/`CLZ` plus one turns mask 1 into a local field value of 1. The two zero inputs bypass both conditional paths; the helper selects trigger index 6 and calls `LPADC_SetConvTriggerConfig` at `0x15e60`. Its stack configuration encodes command field 1; the setter's `TDLY`, `TPRI`, `FIFO_SEL_A`, and `FIFO_SEL_B` fields are zero; its hardware-enable byte is 1, and the composed word has no other set bits. The setter stores the composed `0x01000001` word at ADC0 `+0xa0 + 4*6 = +0xb8`, i.e. `TCTRL[6]`: `TCMD=1` (CMD1) and `HTEN=1`, with the other encoded fields zero. On this caller path the conditional write to ADC `+0x34` is skipped.

## Exact-part request mapping and boundary

The exact-part `fsl_inputmux_connections.h` defines:

`kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna = 21U + (DMA0_REQ_ENA_ID << ENA_SHIFT)`

with `DMA0_REQ_ENA_ID=0x740` and `ENA_SHIFT=8`. This encodes request-enable signal ID `0x74015`. `PERI_INPUTMUX.h` places `DMA0_REQ_ENA_SET` at INPUTMUX base `0x40006000 + 0x748` and documents its write-one-to-set bits. Therefore, the exact-part SDK maps ADC0 FIFO0 request-enable bit 21 to DMA0 channel 21. This is distinct from DMA0 `ENABLESET` bit 21 at DMA0 base `+0x20`, and from ADC0 `DE.FWMDE0` at ADC0 `+0x1c`, even though all three use bit number 21 or 0 in their respective registers.

An all-byte-offset scan of the pinned candidate found no exact little-endian words `0x00074015`, `0x00074016`, `0x40006740`, `0x40006744`, or `0x40006748`. This is only an exact-literal result; computed addresses, split constants, aliased bases, dynamic values, and indirect calls are not excluded.

## Conclusion and limits

This round distinguishes three statically supported setup layers: ADC FIFO0 DMA-enable, DMA0 channel 21 enable/handle configuration, and ADC trigger-control entry `TCTRL[6]` set to CMD1 with hardware triggering enabled. The candidate path is consistent with the exact-part ADC0 FIFO0-to-DMA0-channel-21 mapping, but the inspected caller/helper path does not establish a write to `INPUTMUX.DMA0_REQ_ENA_SET` bit 21 or prove that a separate candidate path enables it. No runtime execution, effective request routing, ADC conversion, DMA transfer, physical sensor mapping, or hardware behavior is established.

## Regression and evidence record

`tests/test_lpadc_dma_trigger_request_boundary_round268.py` pins the image identity and four code-span hashes, the call arguments and literal values, the channel-21 `ENABLESET` operation, the trigger-helper branch/setup and TCTRL store, exact-part register fields, the request-enable enum mapping, and the narrow exact-word scan. The focused regression passed 5/5 after correcting the DMA base/handle literal distinction. This is candidate-static characterization only.