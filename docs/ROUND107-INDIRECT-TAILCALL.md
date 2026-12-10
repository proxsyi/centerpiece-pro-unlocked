# Round 107 — indirect three-register tailcall wrapper

## Identification

- Address: `0x108b4`
- Extent: `[0x108b4, 0x108be)` — 10 bytes
- Local name: `tailcall_pointer_from_0x13001100_base_offset_0x18`
- Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`

## Raw behavior and boundary

The exact body loads the literal `0x13001000` into `r3`, loads a pointer from `[r3 + 0x100]` (the word at `0x13001100`), loads a second pointer from `[base + 0x18]`, then branches with `bx r3`. It does not change `r0`–`r2` or `lr`; therefore the selected target receives the first three core-register arguments and returns directly to this wrapper's caller. The exact 10-byte extent ends at the `bx r3`; the following `nop` at `0x108be` is alignment, and the literal begins at `0x108c0`.

The source model uses three arguments and returns the target's `r0` result. It intentionally leaves the indirect target's identity and higher-level meaning unresolved.

## Caller evidence

The sole raw direct caller is `0x18f96`. Its setup is `r0 = r5` (object pointer), `r1 = 4`, and `r2 = sp + 4` (address of the local output word); it then calls the wrapper. The caller ignores the callback's `r0` result, tests the earlier value saved in `r4`, and later copies the output word from `[sp + 4]` to `[r5 + 0x54]`. This supports the three-argument source call and the ignored return at that site.

## Scope and uncertainty

The pointer chain is loaded dynamically from memory; no fixed callback target is asserted. Static code confirms a direct invocation path into this wrapper, not that the path executed at runtime. Analysis was offline only; no device interaction, firmware build, flash, reset, commit, or push was performed.
