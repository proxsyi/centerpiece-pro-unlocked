# Candidate MCU-family identification: NXP LPC55 lead

**Status update — 2026-11-28:** Static candidate-side evidence now strongly supports an NXP LPC55-family implementation. The strongest indicators are (1) an instruction-level match to the LPC55 flash-controller register layout and command meanings, and (2) a command-6 path that writes the NXP PMC `AOREG1` marker and requests reset in a pattern matching NXP's documented auto-ISP workaround. This is not unit-specific silicon identification. The user reports this candidate is installed; no readback or authenticated attestation confirms that.

## Evidence

- Candidate image: 153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- The candidate's `0x40034000` flash-controller accesses match NXP UM11424's LPC55 register offsets (`CMD`, `STARTA`, `STOPA`, `DATAW0`, `INT_STATUS`, `INT_CLR_STATUS`), 128-bit word addressing, DONE polling, and the `CMD_SET_READ_MODE`, `CMD_BLANK_CHECK`, and `CMD_MARGIN_CHECK` identifiers.[8]
- The candidate's command-6 path writes `0x40020084` by clearing bits 16–19 and setting the nibble to `0xA`, then requests system reset. UM11424 maps `0x40020000 + 0x84` to PMC `AOREG1`.[8]
- NXP LPC55S6x and LPC55S2x/LPC552x errata specify `PMC->AOREG1 |= (0x0A << 16); NVIC_SystemReset();` to invoke auto ISP mode for the documented ROM/date-code conditions.[9][10] The candidate's field-clearing RMW followed by a reset is a highly specific match, not just an address coincidence.
- The captured XPanel client labels command value 6 `CMD_BOOTLOADER` and constructs it with an empty payload. That is client-source evidence only; no physical request was sent.

## Assessment

**Family-level inference:** NXP LPC55 is now the strongest MCU-family hypothesis for the candidate. The paired flash-controller and auto-ISP-workaround matches are substantially more specific than the earlier TI MSPM0G peripheral-base coincidences. The earlier LPC55S6x bridge-table omission was an incomplete negative test: it did not identify the `AOREG1` register, while the UM11424 PMC table and errata now provide a positive mapping.[8][9][10]

The evidence does **not** identify an exact LPC55 part, silicon revision, board revision, ROM version, date code, configuration/fuses, flash protection state, or actual post-reset enumeration. The candidate file is still not an independently acquired image from the keyboard. Candidate-side matching does not prove that a particular unit runs this image or that its ROM follows a particular erratum.

## Consequence for update research

Treat LPC55 ROM auto-ISP as a strongly supported candidate-image interpretation, not a verified physical procedure. Do not send command 6 or any updater based on this finding alone. Exact target identification, bootloader version/configuration, security state, protocol acceptance, image validation, physical flash layout, backup coverage, and recovery safety remain open gates. No bootloader entry, recovery, erase, flash write, or update has been attempted.

For instruction/data-flow detail and preserved evidence, see `docs/NXP-LPC55-CONTROLLER-CORRELATION.md` and `docs/BOOTLOADER-ENTRY-TRACE.md`.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
