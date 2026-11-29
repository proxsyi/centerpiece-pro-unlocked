# Candidate NXP LPC55 peripheral, image-header, and auto-ISP correlation

**Status:** strong candidate-side evidence for NXP LPC55-family compatibility, now including a matching documented boot-image header layout; exact MCU and physical-unit behavior remain unverified. This is static analysis only. The user identifies this public candidate as installed, but there is no unit-specific readback or authenticated attestation.

## Pinned evidence

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Assumed analysis model: raw image linked at address 0, Thumb mode.
- Candidate instruction captures: `research/source-captures/candidate-nxp-flash-controller-thumb-2026-11-28.txt` and `research/source-captures/candidate-lpc55-auto-isp-thumb-2026-11-28.txt`; the flash-pointer literal words also appear in `research/source-captures/candidate-mmio-thumb-disassembly-2026-11-28.txt`.
- Captured host/enum excerpts and original source hashes: `research/source-captures/candidate-command6-client-trace-2026-11-28.txt`.
- Official reference capture: `research/source-captures/nxp-um11424-rev1.6-flash-controller-2026-11-28.txt`.
- NXP LPC55(S)1x/LPC551x image-header capture and candidate cross-check: `research/source-captures/nxp-an13183-lpc55s1x-image-header-2026-11-28.txt`.
- Official ISP errata capture: `research/source-captures/nxp-lpc55-isp-errata-2026-11-28.txt`.

**Repository provenance limit:** the NXP captures preserve selected PDF text excerpts, source URLs, retrieval dates, extraction method, and recorded PDF hashes; the full PDF files are not included here. The host/enum capture preserves byte slices and source hashes, but not the full external JavaScript originals.

## Flash-controller register and command match

NXP UM11424 Rev. 1.6 defines the LPC55S0x/LPC550x flash-controller base as `0x40034000`, with `CMD` at `+0x00`, `STARTA` at `+0x10`, `STOPA` at `+0x14`, `DATAW0` at `+0x80`, `INT_STATUS` at `+0xFE0`, and `INT_CLR_STATUS` at `+0xFE8`. It specifies that start/stop addresses are in 128-bit memory-word units, the stop word is inclusive, and status bit 2 (`DONE`) marks command completion.[8]

Candidate `FUN_0000deb4` at `0xdeb4` loads the literal base `0x40034000`. Its raw instructions write `0xF` to `INT_CLR_STATUS` at `+0xFE8` before issuing the command, compute the inclusive end from `address + length - 1`, extract bits `4..21` from that end and the start address (divide by 16 and retain 18 bits), store those fields at `+0x14/+0x10`, write the command parameter to `+0x00`, and poll `+0xFE0` until bit 2 is set. This is a 128-bit-word index conversion for valid, aligned, in-range inputs; the bounded capture does not establish caller constraints or correct handling of arbitrary unaligned/out-of-range inputs. It then reads status and writes `0xF` to `INT_CLR_STATUS` again, requesting clear of status bits 0–3 (FAIL, ERR, DONE, ECC_ERR), not all possible status bits. The field widths, byte-to-128-bit-word conversion, register offsets, and completion bit align with UM11424.[8]

The raw caller at `0x18f0c` invokes this helper with command **6** and, on the error-mask path, command **5**. UM11424 names those commands `CMD_MARGIN_CHECK` and `CMD_BLANK_CHECK`, respectively. Candidate `FUN_0000f4a0` also writes `DATAW0`, issues command **2**, and polls `DONE`; UM11424 identifies command 2 as `CMD_SET_READ_MODE`.[8] The identified helper call sites therefore characterize flash checks/read-mode setup, not an observed erase/program operation. This bounded call-site finding is not a whole-image proof that no other code can mutate flash.

This exact register-and-command correspondence is substantially more specific than the earlier TI base-address coincidences and supports an NXP LPC55-family interpretation. It does not identify a particular LPC55 part.

The candidate's block-I/O wrappers add a ROM flash-API table-layout correlation. At `0x1080c`, the candidate reads byte `0x130010f6` and compares it with `3`; on the true branch, the erase/program wrappers load the interface pointer at `0x13001100` and call its `+0x08`/`+0x0c` slots. NXP AN12949 Figure 2 places the `flashDriver` pointer at `0x13001100` and lists `flash_erase`/`flash_program` at those offsets.[12] The false branch calls candidate literals `0x1300413b`/`0x1300419d`, whose target implementations are outside the image. This is a strong layout correlation, not proof of the physical MCU, live ROM contents/version, selected branch, or successful flash operations. See `research/source-captures/candidate-rom-flash-api-version-dispatch-2026-11-28.txt`.

## NXP LPC55 image-header layout match

NXP AN13183 Rev. 0 Table 1 documents an LPC55(S)1x/LPC551x Cortex-M33 image layout: initial SP/PC at `0x00/0x04`, the first vector-table region at `0x08`, `imageLength` at `0x20`, `imageType` at `0x24`, `offsetToSpecificHeader` at `0x28`, vector entries at `0x2c`, `imageExecutionAddress` at `0x34`, and more vector entries at `0x38`. For `imageType = 0`, the table specifies `imageLength = 0` and `imageExecutionAddress = 0`; it labels type `0x0000` as a normal image for unsecure boot. The same table distinguishes CRC-image types `0x0002` and `0x0005`, and §5.1 says non-CRC image types are not CRC-checked.[11]

The candidate has exactly those field values at the corresponding offsets: `0x20 = 0`, `0x24 = 0`, `0x28 = 0`, and `0x34 = 0`. Its words at `0x2c/0x30` and `0x38/0x3c` occupy the vector-table fields; its initial words are SP `0x2000e858` and PC `0x0000be8d` (Thumb target `0x0000be8c`). All values were checked against the pinned candidate hash in the source capture. This is a strong image-format correlation to the NXP LPC55(S)1x/LPC551x layout, not proof that the keyboard contains that exact part or ROM.

The captured XPanel client recognizes bootloader candidates `0x361d:0x0201` and `0x1fc9:0x0021`; AN13183's example uses `0x1fc9:0x0022` for its LPC55(S)1x flow. These are client/example identities, not observed enumeration from this keyboard, so the difference cautions against inferring an exact subfamily from the image header alone. The candidate's type-0 field is a non-CRC image type under AN13183's layout, but neither this field nor the candidate's user-reported installation establishes the physical unit's secure-boot state or acceptance policy.[11]

## Command 6: documented LPC55 auto-ISP workaround match

The captured XPanel enum/host excerpts and their source hashes are preserved in `research/source-captures/candidate-command6-client-trace-2026-11-28.txt`; see `docs/BOOTLOADER-ENTRY-TRACE.md`. Candidate dispatcher table entry 6 reaches the handler path ending at `0x57b4`. The bounded Thumb instructions load `0x40020000`, read/write `0x40020084`, clear bits 16–19, and set that nibble to `0xA`. The handler subsequently calls `0x576c`; its instructions write the keyed system-reset request to SCB `AIRCR` at `0xE000ED0C`, execute `DSB`, and loop.

UM11424 identifies `0x40020000` as the PMC base and `+0x84` as `AOREG1`. Its register table describes AOREG1 as ROM-managed; importantly, NXP's specific LPC55 ISP errata document an application-level exception/workaround using this register.[8]

NXP errata for **LPC55S6x** and **LPC55S2x/LPC552x** state that, for the covered ROM bootloader versions/date codes, `runBootloader` does not work as described and prescribe `PMC->AOREG1 |= (0x0A << 16); NVIC_SystemReset();` to invoke auto ISP mode.[9][10] The candidate's read-modify-write clears the four-bit field before setting the same `0xA` pattern, then requests system reset. This is a highly specific match to the documented NXP workaround, not merely a generic reset sequence.

**Inference:** the candidate's command-6 path is strongly consistent with a request to enter NXP LPC55 ROM auto-ISP mode. The errata applies only to named families and stated ROM/date-code conditions; this match does not establish the keyboard's exact MCU, silicon revision, ROM version, configuration, or actual post-reset enumeration. No command was sent and no physical transition was observed.

**Cross-family scope:** UM11424 covers LPC55S0x/LPC550x, while the cited errata cover LPC55S6x and LPC55S2x/LPC552x.[8][9][10] The manual provides the address map used for comparison; the errata provide a symbolic `PMC->AOREG1` workaround for their stated families. This supports a family-level research lead, not proof of a shared address/register map or workaround applicability to an exact keyboard part.

## What this changes—and what it does not

- The earlier characterization of `0x40020084` as an unidentified register is superseded by the NXP PMC/AOREG1 mapping and matching errata sequence.
- The prior LPC55S6x bridge-table comparison was incomplete as a negative test: a bridge-table omission alone did not rule out the register. The direct AOREG1/ISP workaround match is stronger positive evidence.
- The TI MSPM0G literal-base matches remain true observations, but they are less specific than the matching NXP flash-controller layout, auto-ISP workaround, and LPC55 image-header layout; see `docs/MCU-FAMILY-COMPARISON-TI-MSPM0.md` for the corrected comparison.
- Exact MCU/board revision, installed-image identity, ROM configuration, security/protection state, bootloader wire behavior, update-image acceptance, flash geometry, and recoverability remain open. This does not authorize sending command 6 or any update.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
[11] https://www.nxp.com/docs/en/application-note/AN13183.pdf — NXP AN13183 Rev. 0, *Use blhost to Update LPC55(S)1x Firmware through HighSpeed USB Port* (2021-03-15); captured PDF SHA-256 `ffb65a7652454991861eef299102f2712c63f53441e3802b1611b9cea69cd2d9`
[12] https://www.nxp.com/docs/en/application-note/AN12949.pdf — NXP AN12949 Rev. 0, *Flash Programming Tips for LPC5500 Series* (2020-08); captured PDF SHA-256 `b43bd861ac7cedaf73bb4140b8d1a1d9910fc7609969d10c0866149361978795`; Figure 2, page 3/6
