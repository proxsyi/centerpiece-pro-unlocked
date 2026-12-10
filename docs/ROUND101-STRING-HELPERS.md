# Round 101 — bytewise string helpers

Two raw helper entries are now named and their source call expressions reconciled with the register ABI.

## `compare_strings` — `0x0da2`, 20 bytes

Raw code loads one unsigned byte from each input, advances both pointers, and continues while the bytes match and the left byte is nonzero. It returns the left byte minus the right byte in `r0`; no case folding or bounded length check is present. The interval is `[0x0da2, 0x0db6)`, immediately followed by the independent length helper.

Caller evidence includes `0x13060` and `0x1306c`: both load the left string pointer into `r0` and a table string pointer into `r1`; their result is tested for equality. At source entry `0x13058`, raw setup likewise places only the two strings in `r0`/`r1` for each comparison. Removed three decompiler-invented extra arguments from the corresponding first source call.

## `string_length` — `0x0db6`, 16 bytes

Raw code reads successive bytes from the pointer in `r0` until NUL and returns the byte count in `r0`. Its interval is `[0x0db6, 0x0dc6)`. The source declaration was corrected from a pointer return to an unsigned length.

Caller evidence includes `0x47a0`–`0x47a4`, which passes the address of a stack string in `r0` and uses the returned count, and `0x17ee4`–`0x17eee`, where `r0` is the incoming string pointer and the length contributes to the returned size. The source had omitted the pointer argument at this and several other sites; those call expressions now pass the register-verified input (including the path checks at `0x181bc`, `0x1820c`, `0x1825c`, `0x182d4`, and `0x1831a`).

All remaining source references to both old address-derived names were replaced, and source call arities were checked. Names describe only the observed byte operations; broader library or SDK identity is not asserted. Static/offline only; no device interaction, firmware build, flash/reset, commit, or push.
