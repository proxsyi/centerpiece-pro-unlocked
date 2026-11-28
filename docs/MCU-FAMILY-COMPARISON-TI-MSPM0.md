# Historical MCU-family comparison: TI base matches vs NXP LPC55 signature

**Current assessment (2026-11-28):** This file preserves the earlier TI MSPM0G3529-Q1 base-address comparison. Five candidate literal values do match TI Table 8-6, but those matches are not unique and are now outweighed by the candidate's LPC55 flash-controller register/command match and its AOREG1 auto-ISP workaround sequence. NXP LPC55 is the stronger family-level lead; no exact MCU is identified. All findings are static candidate analysis, not unit-specific readback.

## Candidate-to-TI base matches

Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The raw-image-at-zero Thumb model remains an assumption. Official-source excerpts for the historical TI and ADuCM355 comparisons are preserved in `research/source-captures/ti-mspm0g3529-q1-peripheral-map-2026-11-28.txt` and `research/source-captures/aducm355-register-check-2026-11-28.txt`; candidate literal references/disassembly are in `research/source-captures/candidate-mmio-thumb-disassembly-2026-11-28.txt`.

| Candidate address | Candidate-side static observation | TI MSPM0G3529-Q1 Table 8-6 |
|---|---|---|
| `0x40082000` | Literal loaded at `0x31ee`; instructions read `+0x20`, set bit 1, and write back. | WWDT1 base `0x40082000`.[11] |
| `0x40084000` | Literal loaded at `0x10b20`, stored as a runtime peripheral pointer; later pointer use is present. | TIMG0 base `0x40084000`.[11] |
| `0x40094000` | Literal loaded at `0x10abc` and stored as a hardware pointer. | RTC_B base `0x40094000`.[11] |
| `0x400A0000` | Literal loaded at `0x1fa6`; bounded code reads offsets `+0xe0` and `+0x300`. | GPIOA base `0x400A0000`.[11] |
| `0x40100000` | Literal loaded at `0x10ab2` and stored in an object field; later use of that field is unresolved. | UART1 base `0x40100000`.[11] |

The candidate vector word `0x2000e858` lies within TI's documented SRAM Bank 0 range, and the candidate file is smaller than one 256-KiB flash bank. These are compatibility checks only, not proof of TI silicon or an installed-image identity.[11]

## Why these matches no longer lead the assessment

- Candidate command 6 writes `0x40020084`. NXP UM11424 identifies `0x40020000` as the PMC base and offset `+0x84` as `AOREG1`; LPC55S6x and LPC55S2x/LPC552x errata prescribe the same `0xA` field pattern followed by system reset to invoke auto ISP under stated ROM/date-code conditions.[8][9][10]
- The TI peripheral summary does not explain the candidate's command-6 path.[11]
- Candidate literal `0x40034000` is used with `CMD`, `STARTA`, `STOPA`, `DATAW0`, `INT_STATUS`, and `INT_CLR_STATUS` offsets. Those registers, 128-bit word-address units, DONE bit, and command identifiers match the LPC55 flash-controller definition in UM11424.[8] TI Table 8-6 instead lists VREF at `0x40030000` with size `0x2000` and does not list `0x40034000`; table absence alone does not prove an access fault, but this is a mismatch for the exact TI part reviewed.[11]
- Other candidate peripheral-like literals remain unexplained. The TI coincidences are real but do not identify a TI MCU.

## ADuCM355 exact-address lookalike

Analog Devices UG-1262 assigns `0x40020084` to ADuCM355 `GP2OEN`, with the documented OEN field at bits `[15:0]`.[12] The candidate writes a `0xA` pattern to bits 16–19 at the same address, so the ADuCM355 GPIO interpretation does not explain the candidate behavior. The candidate's 153,296-byte image exceeds the ADuCM355's documented 128-KiB flash capacity; its initial stack value `0x2000e858` is outside either documented 32-KiB SRAM mapping (`0x20000000–0x20007fff` and `0x10000000–0x10007fff`) under the raw-image-at-zero assumption.[12][13] This is an address resemblance, not an identification.

## Conclusion and boundary

The TI MSPM0G3529-Q1 and ADuCM355 matches should be retained as comparative leads/false-positive controls, not used as the current target identification. The LPC55 flash-controller and AOREG1/auto-ISP matches are more specific candidate-side evidence.[8][9][10] Exact LPC55 part/revision, physical board identity, ROM configuration, installed image, security state, and post-reset behavior remain unknown. No command 6, reset, recovery, erase, write, or update was attempted. See `docs/NXP-LPC55-CONTROLLER-CORRELATION.md` and `docs/BOOTLOADER-ENTRY-TRACE.md`.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
[11] https://www.ti.com/lit/ds/symlink/mspm0g3529-q1.pdf — TI MSPM0G352x-Q1 Datasheet Rev. B
[12] https://www.analog.com/media/en/technical-documentation/user-guides/ug-1262.pdf — Analog Devices UG-1262 Rev. C ADuCM355 Hardware Reference Manual
[13] https://www.analog.com/en/products/aducm355.html — Analog Devices ADuCM355 Product Page
