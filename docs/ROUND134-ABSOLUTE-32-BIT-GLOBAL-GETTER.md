# Round 134 — 32-bit global getter and caller ABI correction

**Scope:** source-only, static reconstruction of firmware entry `0x1dfbc` in `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Raw body and boundary

The six-byte Thumb body is exactly `[0x1dfbc,0x1dfc2)`:

| Address | Instruction | Effect |
|---|---|---|
| `0x1dfbc` | `LDR r0,[pc,#4]` | Loads the word at literal address `0x1dfc4`. |
| `0x1dfbe` | `LDR r0,[r0]` | Reads the 32-bit word at the loaded address. |
| `0x1dfc0` | `BX lr` | Returns with that word in `r0`. |

The literal at `0x1dfc4` decodes little-endian as `0x20007588`. Thus the local label is `read_u32_at_0x20007588`: it describes the observed load, not the meaning or ownership of the RAM word. The halfword at `0x1dfc2` is zero and the literal occupies `[0x1dfc4,0x1dfc8)`; neither is part of the six-byte body. The following code-like bytes are not assigned to this entry by this note.

The callee reads none of its incoming `r0`–`r3` values. It overwrites `r0` and leaves `r1`–`r3` unchanged. The return is one 32-bit value in `r0`; no second return word is written.

## Direct callers and observed return use

Raw Thumb disassembly of the complete image found four direct `BL` sites:

| Call site | Verified post-call use |
|---|---|
| `0x9f00` | `r0` becomes an index in a store through a separately loaded base (`STR r3,[r9,r0]` at `0x9f0c`). |
| `0xc5e8` | `r0` is an index in a store (`STR r2,[r3,r0]` at `0xc5f0`); the caller sets the stored word to 12. |
| `0x1508c` | `r0` is an index in a store at `0x15090`; the caller sets `r2=22` and `r3=12` before the call. `r1` remains live: it is tested at `0x15092` and, when nonzero, receives the original `r0` argument at `0x15094`. |
| `0x15132` | `r0` is an index in a store at `0x15136`; the caller sets `r2=34` and `r3=12` before the call. |

The call instruction uses the getter's returned `r0` as the variable store offset. The values in `r2` and `r3` at the last two sites are caller-prepared store value/base inputs that survive this register-preserving leaf; they are not getter arguments.

## Source corrections

- Renamed the existing manifest/source entry and every source reference to `read_u32_at_0x20007588`; the catalog size remains six bytes.
- Corrected both calls in `parse_radix_integer_with_end_pointer` to the zero-argument ABI. Its old pseudocode incorrectly represented the getter result as 64 bits and treated the preserved incoming `r1` as the high half; it also modeled the callers' residual `r2`/`r3` values as getter arguments.
- Replaced those false artifacts with the raw caller behavior: the first error path stores `0x16` at `0x0c + r0`, then conditionally writes the original input pointer through `param_2`; the overflow path stores `0x22` at `0x0c + r0` and returns `0xffffffff`. The source arithmetic uses unsigned values for the offset expression.
- Updated the comments and references at the other two direct caller sites.

## Limits and safety

The name does not assert the global's higher-level purpose or prove invocation at runtime. The function census is still provisional; manifest/source agreement does not prove that every raw entry has been found. This round is static/offline only: no device interaction, firmware build, flash, reset, commit, or push was performed.
