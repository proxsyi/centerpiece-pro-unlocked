# Candidate NXP LPC55 peripheral and auto-ISP correlation

**Status:** strong candidate-side evidence for an NXP LPC55-family implementation; exact MCU and physical-unit behavior remain unverified. This is static analysis only. The user identifies this public candidate as installed, but there is no unit-specific readback or authenticated attestation.

## Pinned evidence

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Assumed analysis model: raw image linked at address 0, Thumb mode.
- Candidate instruction captures: `research/source-captures/candidate-nxp-flash-controller-thumb-2026-11-28.txt` and `research/source-captures/candidate-lpc55-auto-isp-thumb-2026-11-28.txt`; the flash-pointer literal words also appear in `research/source-captures/candidate-mmio-thumb-disassembly-2026-11-28.txt`.
- Captured host/enum excerpts and original source hashes: `research/source-captures/candidate-command6-client-trace-2026-11-28.txt`.
- Official reference capture: `research/source-captures/nxp-um11424-rev1.6-flash-controller-2026-11-28.txt`.
- Official ISP errata capture: `research/source-captures/nxp-lpc55-isp-errata-2026-11-28.txt`.

**Repository provenance limit:** the NXP captures preserve selected PDF text excerpts, source URLs, retrieval dates, extraction method, and recorded PDF hashes; the full PDF files are not included here. The host/enum capture preserves byte slices and source hashes, but not the full external JavaScript originals.

## Flash-controller register and command match

NXP UM11424 Rev. 1.6 defines the LPC55S0x/LPC550x flash-controller base as `0x40034000`, with `CMD` at `+0x00`, `STARTA` at `+0x10`, `STOPA` at `+0x14`, `DATAW0` at `+0x80`, `INT_STATUS` at `+0xFE0`, and `INT_CLR_STATUS` at `+0xFE8`. It specifies that start/stop addresses are in 128-bit memory-word units, the stop word is inclusive, and status bit 2 (`DONE`) marks command completion.[8]

Candidate `FUN_0000deb4` at `0xdeb4` loads the literal base `0x40034000`. Its raw instructions write `0xF` to `INT_CLR_STATUS` at `+0xFE8` before issuing the command, compute the inclusive end from `address + length - 1`, extract bits `4..21` from that end and the start address (divide by 16 and retain 18 bits), store those fields at `+0x14/+0x10`, write the command parameter to `+0x00`, and poll `+0xFE0` until bit 2 is set. This is a 128-bit-word index conversion for valid, aligned, in-range inputs; the bounded capture does not establish caller constraints or correct handling of arbitrary unaligned/out-of-range inputs. It then reads status and writes `0xF` to `INT_CLR_STATUS` again, requesting clear of status bits 0–3 (FAIL, ERR, DONE, ECC_ERR), not all possible status bits. The field widths, byte-to-128-bit-word conversion, register offsets, and completion bit align with UM11424.[8]

The raw caller at `0x18f0c` invokes this helper with command **6** and, on the error-mask path, command **5**. UM11424 names those commands `CMD_MARGIN_CHECK` and `CMD_BLANK_CHECK`, respectively. Candidate `FUN_0000f4a0` also writes `DATAW0`, issues command **2**, and polls `DONE`; UM11424 identifies command 2 as `CMD_SET_READ_MODE`.[8] The identified helper call sites therefore characterize flash checks/read-mode setup, not an observed erase/program operation. This bounded call-site finding is not a whole-image proof that no other code can mutate flash.

This exact register-and-command correspondence is substantially more specific than the earlier TI base-address coincidences and supports an NXP LPC55-family interpretation. It does not identify a particular LPC55 part.

## Command 6: documented LPC55 auto-ISP workaround match

The captured XPanel enum/host excerpts and their source hashes are preserved in `research/source-captures/candidate-command6-client-trace-2026-11-28.txt`; see `docs/BOOTLOADER-ENTRY-TRACE.md`. Candidate dispatcher table entry 6 reaches the handler path ending at `0x57b4`. The bounded Thumb instructions load `0x40020000`, read/write `0x40020084`, clear bits 16–19, and set that nibble to `0xA`. The handler subsequently calls `0x576c`; its instructions write the keyed system-reset request to SCB `AIRCR` at `0xE000ED0C`, execute `DSB`, and loop.

UM11424 identifies `0x40020000` as the PMC base and `+0x84` as `AOREG1`. Its register table describes AOREG1 as ROM-managed; importantly, NXP's specific LPC55 ISP errata document an application-level exception/workaround using this register.[8]

NXP errata for **LPC55S6x** and **LPC55S2x/LPC552x** state that, for the covered ROM bootloader versions/date codes, `runBootloader` does not work as described and prescribe `PMC->AOREG1 |= (0x0A << 16); NVIC_SystemReset();` to invoke auto ISP mode.[9][10] The candidate's read-modify-write clears the four-bit field before setting the same `0xA` pattern, then requests system reset. This is a highly specific match to the documented NXP workaround, not merely a generic reset sequence.

**Inference:** the candidate's command-6 path is strongly consistent with a request to enter NXP LPC55 ROM auto-ISP mode. The errata applies only to named families and stated ROM/date-code conditions; this match does not establish the keyboard's exact MCU, silicon revision, ROM version, configuration, or actual post-reset enumeration. No command was sent and no physical transition was observed.

**Cross-family scope:** UM11424 covers LPC55S0x/LPC550x, while the cited errata cover LPC55S6x and LPC55S2x/LPC552x.[8][9][10] The manual provides the address map used for comparison; the errata provide a symbolic `PMC->AOREG1` workaround for their stated families. This supports a family-level research lead, not proof of a shared address/register map or workaround applicability to an exact keyboard part.

## What this changes—and what it does not

- The earlier characterization of `0x40020084` as an unidentified register is superseded by the NXP PMC/AOREG1 mapping and matching errata sequence.
- The prior LPC55S6x bridge-table comparison was incomplete as a negative test: a bridge-table omission alone did not rule out the register. The direct AOREG1/ISP workaround match is stronger positive evidence.
- The TI MSPM0G literal-base matches remain true observations, but they are less specific than the matching NXP flash-controller layout and auto-ISP workaround; see `docs/MCU-FAMILY-COMPARISON-TI-MSPM0.md` for the corrected comparison.
- Exact MCU/board revision, installed-image identity, ROM configuration, security/protection state, bootloader wire behavior, update-image acceptance, flash geometry, and recoverability remain open. This does not authorize sending command 6 or any update.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
