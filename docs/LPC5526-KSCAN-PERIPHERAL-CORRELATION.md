# LPC5526 kscan peripheral correlation

**Purpose:** compare the physically identified `LPC5526JBD100` against the candidate firmware's statically reconstructed ADC/DMA path before implementing any board-facing scanner. This is an offline source/header comparison; it is not proof that the candidate's ADC task ran on the keyboard, that its channels map to physical keys, or that any register sequence is safe to execute.

## Evidence sources and confidence boundaries

| Claim | Evidence | Status |
|---|---|---|
| Physical part is `LPC5526JBD100` | Chip marking on the supplied board photo; corroborated by live bootloader flash size and official NXP part data; see `HARDWARE-SOFTWARE-MAP.md` §2.1 | Confirmed physical identification |
| Candidate bytes are present in the readable flash prefix | The 153,296-byte candidate equals backup range `[0,153296)` byte-for-byte; the full readable backup and its hash are recorded in `HARDWARE-SOFTWARE-MAP.md` §7 | Confirmed byte identity for readable prefix; not authentication or proof of runtime execution |
| Candidate LPADC FIFO register path matches LPC5526 layout | Candidate reads `ADC0+0xE0` and `ADC0+0x300`, writes watermark value `2` to `+0xE0`, and sets bit 0 at `+0x1C`; exact-part `PERI_ADC.h` identifies FCTRL0/FCOUNT/FWMARK, RESFIFO0 and DE.FWMDE0 at those offsets | Strong register/field correspondence from static code and exact-part header; no runtime proof |
| Exact-part NXP pack contains LPADC, DMA, SCT, IOCON | Official `NXP.LPC5526_DFP.26.06.00.pack`, locally unpacked; `LPC5526_features.h` and CMSIS peripheral headers | Confirmed target silicon support |
| Candidate selector and exact-part DMA request number | Candidate passes selector 21 to its DMA setup helper and enables DMA common bit 21; exact-part `fsl_dma.h` defines request 21 as ADC0 FIFO0 and 22 as FIFO1 | Numeric correspondence only; helper `0x1007c` is also observed to write zero to LPC5526 `SYSCON.FCCLKSEL6` (`0x400002c8`), not the `INPUTMUX.DMA0_REQ_ENA_SET` route; other candidate routing code remains unverified |
| Physical sensor-to-ADC pin/channel/key mapping | No schematic, verified PCB net tracing, or live input-sample capture ties any LPADC input to a key | Unknown; do not assign channels or configure pins by guess |

## Exact-part SDK findings

All points below are read from NXP's own device-specific files in the pack, not inferred from an LPC55S69 reference project:

- `LPC5526_features.h` reports `FSL_FEATURE_SOC_LPADC_COUNT = 1`, `FSL_FEATURE_SOC_DMA_COUNT = 2`, and `FSL_FEATURE_SOC_SCT_COUNT = 1`.
- LPADC feature macros report two result FIFOs, B-side channels present, 15 command slots, and the LPADC feature set for this part. The CMSIS `ADC_Type` layout places `RESFIFO[0]` at offset `0x300` and `RESFIFO[1]` at `0x304`.
- `LPC5526_COMMON.h` defines non-secure `ADC0_BASE = 0x400A0000`, `DMA0_BASE = 0x40082000`, `DMA1_BASE = 0x400A7000`, and `SCT0_BASE = 0x40085000`.
- The exact-part `fsl_dma.h` maps ADC0 FIFO0 and FIFO1 to DMA request sources 21 and 22. Its DMA descriptor is four 32-bit words: transfer config, source end address, destination end address, and next-descriptor pointer. `PERI_DMA.h` specifies 23 DMA channels.
- The official LPADC, DMA, and SCTimer driver sources each pass a host-side compiler syntax check targeting Cortex-M33 with `CPU_LPC5526JBD100` and the exact pack headers. This confirms the vendor's driver interfaces are available for the identified part; it does **not** establish hardware operation or justify copying those C drivers into the Rust implementation.

## Candidate-to-target comparison

The installed readable image prefix is now byte-identical to the pinned public candidate, and the candidate's ADC0 FIFO register path has more than an address-only match. Candidate routines at `0x1fa4`/`0x2ee4` poll `ADC0+0xE0`, read `ADC0+0x300`, write `0x00020000` to `+0xE0`, and enable bit 0 at `+0x1C`. In the LPC5526 exact-part header, those are `FCTRL[0]`/`FCOUNT`, `RESFIFO[0]`, watermark level 2, and FIFO0 DMA enable. The pinned disassembly and header comparison are recorded in `research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md`.

The 72-transfer candidate path at `0x1fa4` calls the descriptor builder at `0x1a50`, which creates two linked four-word descriptors. Its transfer configurations decode to 69 plus 3 32-bit transfers, fixed source increment 0, and destination increment 1; the source is `0x400A0300` and the destination begins at `0x20005430`. These descriptor fields and the target's four-word descriptor shape correspond to the exact-part DMA API.

The candidate also uses DMA0 base `0x40082000`, enables DMA common bit 21, and passes selector 21 to its setup helper. The exact-part SDK assigns request source 21 to ADC0 FIFO0 (and 22 to FIFO1). A bounded instruction trace of helper `0x1007c` (called from `0x1a50`) shows that, for DMA0 base, it maps to index 0, loads table halfword `0x2a20`, and writes a 32-bit zero to `0x400002c8`. The LPC5526 headers identify this as `SYSCON.FCCLKSEL6`, not the ADC0 FIFO0 request-enable register. This helper-specific observation is not a census of all candidate INPUTMUX activity: the candidate also has a generic INPUTMUX store helper, a statically traced SCT input setup (`SCT0_INMUX[1]=16`, `[2]=13` in the `0x6154` tail target), a PINTSEL path, and dynamic DMA trigger-routing code. A bounded disassembly of the cataloged function at `0xdae4` (`dma_mcux_lpc_configure`, manifest extent 952 bytes) shows two calls to the generic helper `0x1ac06`, both with base `0x40006000`; their indexes and encoded values come from runtime configuration/context. The helper's high 12 encoded bits determine the register byte offset and its low 20 bits the stored payload. Without tracing those configuration records, these calls do not identify the target register or value. The exact part separates `DMA0_ITRIG_INMUX[]` at `INPUTMUX+0xe0` from `DMA0_REQ_ENA_SET` at `+0x748`; only the latter enables the ADC0 FIFO0 request mapping named by `kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna` (bit 21). No evidence in this pass shows a write to `+0x748` or request-enable bit 21. A separate setup call at `0x3210` writes encoded value `0x000e1300` through the generic helper to `SCT0_INMUX[1]`; the exact selector field is `0x1f`, so this remains an unexplained candidate-vs-target value, not a validated mapping. These are static discrepancies/partial correspondences, not proof of runtime failure or physical wiring. **The effective request route remains unresolved; do not copy unexplained writes into replacement firmware.**

The byte match and static register correspondence do not prove that this path executes at runtime or that any command/channel selects a particular physical sensor. Board pin mux, analog channel selection, scan timing, trigger polarity, calibration, and the eight-by-nine software-slot to physical-key mapping remain unknown. The protected flash tail is also outside the backup.

## Next evidence needed before board scanner code

1. Reconcile the candidate's DMA request helper/MMIO routing instruction-by-instruction against LPC5526 `INPUTMUX` and DMA definitions; numeric selector 21 alone is insufficient.
2. Obtain a trustworthy board-revision schematic/netlist or perform authorized, non-invasive continuity tracing to map sensor outputs and scan-drive lines to package pins. Do not use SDK `pin_mux.c` defaults as a substitute; that template is not the Centerpiece Pro board design.
3. Cross-check pin analog/digital mux functions against the official LPC5526 package pin tables, then map only confirmed physical nets to LPADC channels and scan-drive GPIO/SCT outputs.
4. Keep the read-only backup/recovery evidence separate from authorization. The current user instruction requires separate approval before any device write or flash; no write/erase/program command is permitted under this work item.

Until these checks close, continue only host-testable Rust abstractions and offline comparisons. Never flash the current `kb-mcu` demonstration binary as a keyboard replacement: it is not a complete USB/ADC keyboard firmware.
