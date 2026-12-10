# Round 97 — fixed-argument callback tailcall

- Address: `0x4afc`
- Extent: 10 bytes, `[0x4afc, 0x4b06)`; the following 2-byte NOP is outside this entry.
- Name: `tailcall_callback_with_fixed_constants`.

Raw Thumb instructions move incoming `r0` (callback target) to `r3`, set callback argument `r2=1`, load `r1=0x00022d91` from `0x4b08`, load `r0=0x20001213` from `0x4b0c`, and tail-branch through `r3`. Thus the callback receives three arguments and its return register passes through unchanged. The literals are decoded from the exact pool bytes.

A Thumb pointer `0x4afd` occurs in data at offset `0x1e690`. This establishes an indirect reference candidate only; the table owner, dispatch path, and runtime invocation are not established, and no direct caller was confirmed. The source file's prior note that this was the only small trampoline remains structurally accurate but the symbol and its manually-assigned-name list were updated.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
