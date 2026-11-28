# Candidate MCU-family identification: NXP LPC55 lead

**Status update — 2026-11-28:** Static candidate-side evidence strongly supports NXP LPC55-family compatibility. Three specific indicators now align: (1) the LPC55 flash-controller register layout and command meanings, (2) the command-6 `AOREG1`/reset path matching NXP's documented auto-ISP workaround, and (3) the candidate image's type-0 header matching NXP's LPC55(S)1x/LPC551x image-layout table. This remains candidate analysis, not unit-specific silicon identification. The user reports this candidate is installed; no readback or authenticated attestation confirms bit-for-bit identity.

## Evidence

- Candidate image: 153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- The candidate's `0x40034000` flash-controller accesses match NXP UM11424's LPC55 register offsets (`CMD`, `STARTA`, `STOPA`, `DATAW0`, `INT_STATUS`, `INT_CLR_STATUS`), 128-bit word addressing, DONE polling, and the `CMD_SET_READ_MODE`, `CMD_BLANK_CHECK`, and `CMD_MARGIN_CHECK` identifiers.[8]
- The candidate's command-6 path writes `0x40020084` by clearing bits 16–19 and setting the nibble to `0xA`, then requests system reset. UM11424 maps `0x40020000 + 0x84` to PMC `AOREG1`.[8]
- NXP LPC55S6x and LPC55S2x/LPC552x errata specify `PMC->AOREG1 |= (0x0A << 16); NVIC_SystemReset();` to invoke auto ISP mode for the documented ROM/date-code conditions.[9][10] The candidate's field-clearing RMW followed by a reset is a highly specific match, not just an address coincidence.
- Candidate offsets `0x20`, `0x24`, `0x28`, and `0x34` contain zero; these correspond to `imageLength`, `imageType`, `offsetToSpecificHeader`, and `imageExecutionAddress` in AN13183 Table 1's LPC55(S)1x/LPC551x layout. Type `0x0000` is the note's normal unsecure-boot image, with zero length and execution address; the candidate's surrounding vector-table words occupy the same documented offsets.[11]
- The captured XPanel client labels command value 6 `CMD_BOOTLOADER` and constructs it with an empty payload. That is client-source evidence only; no physical request was sent.

## Assessment

**Family-level inference:** NXP LPC55 is now the strongest MCU-family hypothesis for the candidate. The flash-controller mapping, auto-ISP workaround, and LPC55 image-header layout provide multiple specific candidate-side correlations, substantially stronger than the earlier TI MSPM0G peripheral-base coincidences. The image header's match to AN13183's LPC55(S)1x/LPC551x table does not identify that exact subfamily; the captured client's bootloader filters are not live enumeration, and its `0x1fc9:0x0021` filter differs from AN13183's `0x1fc9:0x0022` example.[8][9][10][11] A source-level trace now shows that this filter is only a VID/PID selector; NXP's UG10055 documents `0x1fc9:0x0021` for MCU-Link in ISP mode, and a separate NXP Community user reports an ISP-mode MCU-Link enumerated as HID with that pair. The user report is not an official descriptor for the exact variant, but it makes a WebHID collision plausible. This PID is neither keyboard-unit identity nor exact-part evidence. The vendor-specific alternative `0x361d:0x0201` is likewise only a captured filter, not an observed bootloader enumeration. See `research/source-captures/keyboard-bootloader-device-filter-2026-11-28.txt`.

The evidence does **not** identify an exact LPC55 part, silicon revision, board revision, ROM version, date code, configuration/fuses, flash protection state, or actual post-reset enumeration. The candidate file is still not an independently acquired image from the keyboard. Candidate-side matching does not prove that a particular unit runs this image or that its ROM follows a particular erratum.

## Consequence for update research

Treat LPC55 ROM auto-ISP and the type-0 image header as strongly supported candidate-image interpretations, not verified physical procedures. The header match is useful for future image preparation, but it does not establish the unit's secure-boot configuration or exact acceptance rules. Do not send command 6 or any updater based on this finding alone. Exact target identification, bootloader version/configuration, security state, protocol acceptance, physical flash layout, backup coverage, and recovery safety remain open gates. No bootloader entry, recovery, erase, flash write, or update has been attempted.

For instruction/data-flow detail and preserved evidence, see `docs/NXP-LPC55-CONTROLLER-CORRELATION.md` and `docs/BOOTLOADER-ENTRY-TRACE.md`.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
[11] https://www.nxp.com/docs/en/application-note/AN13183.pdf — NXP AN13183 Rev. 0, LPC55(S)1x firmware update and image format (2021-03-15); captured PDF SHA-256 `ffb65a7652454991861eef299102f2712c63f53441e3802b1611b9cea69cd2d9`
