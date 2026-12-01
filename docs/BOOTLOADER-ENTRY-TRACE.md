# Candidate command 6: NXP LPC55 auto-ISP correlation

**Status: LIVE-CONFIRMED, 2026-12-01.** Explicitly authorized `CMD_BOOTLOADER` was sent to the
user's unit (on Rita/Windows) and the device reset into a real bootloader that re-enumerated as
VID 0x361D / PID 0x0201, **manufacturer string "NXP SEMICONDUCTOR INC."** -- the device names its
own silicon vendor. A GetProperty(1) query (standard NXP framing) returned status success with tag
`0xa7`, matching this project's prior command-tag research exactly. A Reset command (tag `0x0b`)
then returned the device to normal application mode, verified via identical CMD_PING/CMD_VERSION
responses (same firmware `0.6.2-362dfdd`) before and after. Full sequence, raw bytes, and decode:
`research/source-captures/keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt`. This
confirms the hypothesis below was correct; it does NOT establish flash geometry, protected regions,
security/readout-protection state, or write/erase acceptance -- only GetProperty(1) and Reset were
sent, no ReadMemory/WriteMemory/FlashEraseRegion/FlashEraseAll.

**Prior status (static only, retained below for the original reasoning):** strong candidate-side evidence that command 6 is intended to request NXP LPC55 ROM auto-ISP. The exact MCU and physical-unit transition remain unverified. The user identifies the public candidate as installed, but no unit-specific readback or authenticated attestation exists. This analysis is static only; command 6 was not sent.

## Pinned evidence

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Host/enum source excerpts, original capture paths, byte counts, hashes, and offsets: `research/source-captures/candidate-command6-client-trace-2026-11-28.txt`.
- Candidate instruction evidence: `research/source-captures/candidate-lpc55-auto-isp-thumb-2026-11-28.txt`.
- Official NXP excerpts: `research/source-captures/nxp-um11424-rev1.6-flash-controller-2026-11-28.txt` and `research/source-captures/nxp-lpc55-isp-errata-2026-11-28.txt`.

**Repository provenance limit:** the captured host/enum byte slices are preserved with offsets, lengths, and source hashes, but the full JavaScript originals remain outside this repo at paths recorded in the capture. The NXP captures preserve selected PDF text excerpts and recorded PDF hashes, not the full PDF files.

## Host request and candidate dispatch

The captured function evaluates `s()` once as a standalone expression, then evaluates it again as the conditional. If that second result is truthy, it evaluates `s()` a third time as the first argument to `Gr(s(), dt.CMD_BOOTLOADER, new Uint8Array(0), zr)`. The excerpt does not establish whether the first and third values are identical or whether the third is truthy. This is captured-client source construction only, not a physical exchange.

The candidate dispatcher at `0x4380` uses a halfword table beginning at `0x4384`; index 6 reads halfword `0x006a` at `0x4390`, resolving to `0x4458`. The candidate code at `0x4458` prepares response/delay calls and branches to `0x57b4`. These offsets and the hash-pinned disassembly are preserved in the capture above.

At `0x57b4`, the candidate raises the BASEPRI ceiling, disables interrupts, and calls helper routines whose full effects are outside this trace. It then loads the literal base `0x40020000`, reads register `0x40020084`, clears bits 16–19, sets those bits to the pattern `0xA`, and writes the result back. After a software-counter loop, it calls `0x576c`. The literal words at `0x5788` and `0x578c` are `0xe000ed00` and `0x05fa0004`; the routine reads SCB `AIRCR` at `0xe000ed0c`, preserves its PRIGROUP bits 8–10, writes VECTKEY plus SYSRESETREQ, executes `DSB`, and loops. The literal words and bounded instructions are reproduced in `research/source-captures/candidate-lpc55-auto-isp-thumb-2026-11-28.txt`.

## NXP LPC55 match

NXP UM11424 identifies `0x40020000` as the PMC base and register `+0x84` as `AOREG1`, a ROM-managed always-on register.[8] NXP errata for LPC55S6x and LPC55S2x/LPC552x document the specific workaround `PMC->AOREG1 |= (0x0A << 16); NVIC_SystemReset();` to invoke auto ISP mode for the stated ROM bootloader versions/date-code conditions.[9][10]

**Scope caveat:** UM11424 covers LPC55S0x/LPC550x, whereas the cited errata cover LPC55S6x and LPC55S2x/LPC552x.[8][9][10] The manual's address map and the errata's symbolic workaround are correlated clues across LPC55 documentation; together they do not prove that the same address/register mapping applies to any exact target part.

The candidate uses a read-modify-write that first clears the same four-bit field and then writes the `0xA` pattern, followed by a system-reset request. This is a highly specific match to the documented LPC55 auto-ISP workaround, rather than merely a generic reset path. NXP UM11424 also matches the candidate's separate flash-controller base/register layout; details are in `docs/NXP-LPC55-CONTROLLER-CORRELATION.md`.[8]

**Inference:** the candidate's command-6 path strongly supports an NXP LPC55-family implementation and appears intended to request ROM auto-ISP. The cited errata do not identify the keyboard's exact part, silicon revision, ROM bootloader version, date code, fuses/configuration, or post-reset destination. They do not prove that the candidate image is installed or that the physical keyboard enters ISP. Do not send command 6 or an update on the strength of this static correlation alone.

## What remains unknown

- Exact MCU part and silicon revision, board revision, and unit-specific installed-image identity.
- Which NXP ROM/bootloader version and configuration apply, and whether the documented workaround is active on this unit.
- Actual post-reset USB identity, wire framing, command acceptance, flash geometry/protection, artifact validation, and recovery behavior.
- Effects of opaque helper calls preceding the AOREG1 write.

No device enumeration, HID report, reset, recovery entry, erase, write, firmware execution, or update occurred during this work.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
