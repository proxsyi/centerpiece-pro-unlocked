# Round 78: bounded payload CRC16 helper and return ABI

Date: 2026-12-06

Static/offline only. Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1d164`

Added `copy_payload_append_crc16_and_notify`, span `[0x1d164,0x1d1f0)` (140 bytes). The entry is a direct Thumb branch target from `0x1ce26`, begins with a six-register save, and returns within the span on both paths; the next cataloged entry begins at `0x1d1f0`.

Raw behavior: if the byte at input offset `+12` is nonzero, it returns `0xffffff7a` (`-134`). Otherwise it reads a 16-bit length at `+0x162`, copies that many bytes from `+0x166` to the destination at input pointer `+4`, writes the two bytes at `+0x164/+0x165` before the copied data, computes CRC16 with polynomial `0xa001` and initial value `0xffff` over those two bytes plus the payload, and appends the CRC low byte then high byte. It stores the CRC at input offset `+0x262`, the resulting length (payload length + 4) at destination offset `+0x50`, and destination+`0x52` at destination offset `+0x0c`. Success returns zero.

The function then calls `0x1cfd2`, conditionally calls `0x1cf6e` using a pointer and byte from destination offset `+0x10`, and conditionally invokes an indirect target loaded through destination[0] → `+8` → `+28`. These calls and the callback route are retained as unresolved local references; the final indirect call's full register/argument contract is not established here. No protocol or subsystem identity is inferred.

## CRC return ABI correction

Corrected the source declaration of `crc16_reflect` from `void` to `ushort` and returned the final accumulator. Raw `0x17566` leaves the computed checksum in `r0`; its caller at `0x7fce` stores `r0` as a halfword, and the new caller at `0x1d1a6` also consumes `r0` as a checksum. This fixes a source/decompiler ABI mismatch and preserves the observed checksum result at both call sites.

## Limits

This establishes the entry span and local byte-copy/CRC/dispatch behavior, not successful runtime invocation or the semantics of the unresolved callback chain. Other gaps in the raw census remain under review.
