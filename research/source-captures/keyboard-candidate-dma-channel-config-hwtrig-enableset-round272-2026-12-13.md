# Candidate DMA channel CFG / ENABLESET trace — Round 272

**Scope:** offline, candidate-static raw-firmware analysis only. No USB/HID or device access, reset, write, erase, flash, or hardware-parity operation was performed.

## Pinned inputs

- Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Candidate entry: manifest row `dma_mcux_lpc_configure`, half-open extent `[0xdae4,0xde9c)`, SHA-256 `a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90`.
- Test: `tests/test_dma_dynamic_channel_enable_set_round272.py`.
- Exact-part definitions: `keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h`, `cmsis/periph/PERI_DMA.h`, `cmsis/periph/PERI_INPUTMUX.h`, and `drivers/fsl_dma.h`.

## Raw candidate dataflow

At entry, raw code copies incoming `r0` to `r6` (`0xdaec`) and incoming `r2` to `r5` (`0xdaea`). In the bounded store sequence:

- `0xdd0c` loads `[r6,#4]`; `0xdd10` dereferences that pointer to obtain a dynamic base. `0xdd0e` loads the halfword at `[r5,#2]`; `0xdd12` extracts bits 5..11. `0xdd16` forms `base + 16*channel`; `0xdd1a` reads the word at `+0x400`; `0xdd20` ORs `0x2`; and `0xdd24` stores it back at `+0x400`.
- Exact LPC5526 headers define `DMA0_BASE_NS=0x40082000`, `DMA_CHANNEL_COUNT=23`, the `CHANNEL[]` array at offset `0x400` with stride `0x10`, `DMA_CHANNEL_CFG_HWTRIGEN_MASK=0x2`, and `DMA_CHANNEL_CFG_PERIPHREQEN_MASK=0x1`. Thus, **if** the runtime base is DMA0 and the extracted channel is valid (0..22), the bounded store is a read/modify/write of `DMA0.CHANNEL[channel].CFG` setting bit 1 (`HWTRIGEN`). It does not set bit 0 (`PERIPHREQEN`). The code sequence uses the extracted field directly; this round does not establish the source object's initialization or all upstream validation of that field.
- At `0xdd28`–`0xdd46`, code reloads the same configuration halfword, extracts bits 10..11 as a group and bits 5..9 as an index, constructs `1 << index`, reads `base + 0x20 + 4*group`, ORs that mask, and writes it back. This matches the exact SDK's `DMA_CHANNEL_GROUP(channel) = channel >> 5`, `DMA_CHANNEL_INDEX(channel) = channel & 0x1f`, and DMA common-register layout. For valid LPC5526 channels 0..22, group is 0 and the target is `DMA0.COMMON[0].ENABLESET` at `0x40082020`, with bit equal to the selected channel.
- At `0xde3a`–`0xde52`, a separate path reloads a config pointer from `[sp,#12]`, reads its base field at `+8` and an unsigned byte index at `+12`, computes `base + 16*index`, reads the CFG word at `+0x400`, and conditionally ORs bit 0 when the flag loaded at `[sp,#36]` is nonzero (`0xde4c`–`0xde52`). If the runtime base is DMA0 and the index is valid (0..22), this conditionally sets `DMA0.CHANNEL[index].CFG.PERIPHREQEN`. The bounded sequence does not show an index range check; config/base provenance and validation elsewhere remain unresolved.
- For the illustrative packed-field value selecting channel 21, the common-register operation targets `0x40082020` with mask `0x00200000` (DMA0 channel-enable bit 21); the first CFG operation targets `0x40082550` and ORs the distinct `HWTRIGEN` bit `0x2`. The separate byte-indexed path uses bit `0x1` (`PERIPHREQEN`), not the INPUTMUX request-enable bit. These are candidate-static address/value calculations, not observed runtime register values or proof that the configuration routine executes.

The pinned data at `0x1e21c` is `0x223d8`, and the word at `0x223d8` is `0x40082000`. This is a candidate data/context pointer chain consistent with DMA0 as a possible base, but does not prove that object `0x1e218` is passed to this function or that this path is invoked.

## Keep INPUTMUX distinct

The function has separate helper calls at `0xdd52` and `0xdd64`. Their PC-relative loads at `0xdd4e` and `0xdd5c` resolve to the little-endian word at `0xdeb0`, `0x40006000` (`INPUTMUX_BASE_NS`). The exact LPC5526 `PERI_INPUTMUX.h` places `DMA0_REQ_ENA_SET` at offset `0x748`, address `0x40006748`. That register is distinct from DMA0 `COMMON[0].ENABLESET` at `0x40082020`; the shared phrase “bit 21” must not collapse DMA channel 21 into INPUTMUX request-enable bit 21. The helper calls' dynamic index/payload do not establish a write to `0x40006748` or selection of ADC0 FIFO0.

## Limits / remaining work

- Candidate context/config provenance, initialization, call path, and runtime invocation remain unproved. The object-pointer chain is conditional.
- This note does not establish effective ADC0 FIFO0 routing or a write to `INPUTMUX.DMA0_REQ_ENA_SET` bit 21.
- The candidate direct stores at `0xdc4e` and `0xdd08` remain outside this round's asserted store-path conclusions and need their own bounded def-use/exact-part crosswalk. Computed, indirect, and alternate paths remain open.
- No firmware source semantics, Rust behavior, hardware state, or device capability was changed or tested.
