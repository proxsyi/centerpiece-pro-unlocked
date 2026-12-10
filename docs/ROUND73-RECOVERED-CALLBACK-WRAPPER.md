# Round 73: recovered callback wrapper at 0x1801c

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Change

Added the previously omitted 8-byte entry at `0x0001801c` to the source and manifest as `tailcall_13974_with_r0_1_r1_0`.

## Raw evidence

The exact range `[0x1801c,0x18024)` contains `movs r1,#0`, `movs r0,#1`, and `b.w 0x18008`. The target `0x18008` is a four-byte thunk that branches to `0x13974`. The wrapper therefore tail-forwards the fixed register values `r0=1`, `r1=0` to `0x13974`. The range ends exactly where the next cataloged function, at `0x18024`, begins.

A full aligned-word scan of the pinned firmware found 46 occurrences of the Thumb pointer value `0x0001801d`, concentrated in data between `0x24e84` and `0x2505c`; this supplies pointer-reference evidence. No direct `bl` caller was identified. The name describes only the constant setup and tail branch; the target operation's meaning is not asserted.

## Limits

The source body is a decompiler-style call expression for the proven tail branch; the adjacent target's reconstructed prototype remains imperfect, so no signature claim beyond raw `r0`/`r1` values is made. Catalog completeness remains provisional.
