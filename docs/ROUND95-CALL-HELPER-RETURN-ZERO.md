# Round 95 — call helper and return zero

- Address: `0x15dba`
- Extent: 10 bytes, `[0x15dba, 0x15dc4)`.
- Name: `call_helper_at_0x505c_then_return_zero`.

Raw Thumb instructions save `r3`/LR, call `0x505c` with the incoming argument registers still live, overwrite `r0` with zero, restore `r3`, and return. The reconstructed signature forwards the four incoming register arguments to the call; the helper's return is discarded. A Thumb pointer value `0x15dbb` occurs at firmware offset `0x1efb0`, but that data reference alone does not prove runtime dispatch. No direct callsite was established in the source catalog.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
