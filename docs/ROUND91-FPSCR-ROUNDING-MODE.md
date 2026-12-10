# Round 91 — FPSCR rounding-mode extraction

## Entry

- Address: `0x1dfb2`
- Extent: 10 bytes (`[0x1dfb2, 0x1dfbc)`)
- Name: `get_fpscr_rounding_mode_bits`

## Raw evidence

The bounded Thumb body executes `VMRS r0, FPSCR`, masks `r0` with `0x00c00000`, then returns. This extracts the FPSCR rounding-mode field (bits 23:22), without asserting any broader floating-point policy.

The direct caller at `0x15a...` is in the floating-point rounding routine: it branches on a zero result and separately on `0x00400000` while adjusting the computed result. The caller evidence corroborates the field interpretation; it does not establish runtime coverage.

## Scope

Static/offline analysis only. No hardware interaction, firmware build, flash/reset, commit, or push was performed.
