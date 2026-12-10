# Round 110 — pointer-referenced keymap initializer at `0x17342`

## Result

Added the 14-byte entry at `0x17342` as `initialize_keymap_state_and_copy_template_return_zero` in `MANIFEST.csv` and `src/module_00016000_00017fff.c`.

## Raw boundary and reference evidence

- The word at `0x1e1c8` is `0x00017343`; clearing the Thumb bit points to `0x17342`.
- Raw code at `0x17342` starts with `push {r3,lr}`, supporting an entry boundary. Its complete sequence is `bl 0x8e3c`, `bl 0x8e5c`, `movs r0,#0`, `pop {r3,pc}`.
- The return is at `0x1734e`; the next cataloged entry begins at `0x17350`. The extent `[0x17342,0x17350)` is 14 bytes and contains no literal pool.
- The preceding raw control flow at `0x1733c` branches back to `0x1730a`; `0x1733e`–`0x17340` contains `movs r0,#0; bx lr`. This evidence is retained as neighboring code, not absorbed into the independently pointer-referenced entry.
- No immediate `BL` or `B.W` reference to `0x17342` was found inside current manifest extents. The word at `0x1e1c8` is a reference only; its producer/dispatch path and runtime invocation remain unverified.

## Behavior directly supported

The wrapper calls `initialize_keymap_state_bytes` at `0x8e3c`, then `copy_keymap_template_3264_bytes` at `0x8e5c`, discards any return value from the second call by explicitly setting `r0` to zero, and returns zero. The first helper writes fixed state bytes; the second copies `0xcc0` (3,264) bytes from `0x20020c74` to `0x2000658c`. The wrapper itself has no formal input parameters. Its raw push/pop also preserves incoming `r3`; that extra caller-saved-register effect is not encoded in the C pseudocode.

The local name describes only the verified helper sequence and return. Pointer-table membership does not establish that this wrapper is invoked.

## Safety boundary

Analysis used the local firmware image offline. No device interaction, firmware build, flash, reset, commit, or push was performed.
