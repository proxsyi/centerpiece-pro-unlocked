# Round 132 — global-mask index predicate and tail-return ABI

## Scope and provenance

- Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Raw analysis: image mapped at `0x00000000`, Thumb mode; static/offline only.
- Catalog entry: `0x9094`, eight code bytes `[0x9094,0x909c)`.

## Raw behavior and boundary

At `0x9094`, `LDR r3` resolves through the word at `0x909c` to address `0x2000735c`; `LDR r1,[r3]` loads that global mask word. The function leaves incoming `r0` unchanged and tail-branches at `0x9098` to the existing predicate at `0x17350`. That predicate returns its boolean result in `r0`. The literal word `[0x909c,0x90a0)` is outside the function; the next cataloged entry begins at `0x90a0`.

The target computes the register-shift bit test and returns true when the input is zero, when its selected mask bit is set, or when the low-byte shift count is 32–255 (ARM register `LSL` produces zero for those counts). For counts below 32, the checked bit is `input & 0xff`; the special zero case compares the full input, not just its low byte. The C model now uses unsigned shifting with an explicit `>=32` case, avoiding undefined C shifts while matching the raw behavior.

## Callers and ABI

A full-image Thumb disassembly found two direct `BL` callers:

| Site | Input and return use |
|---|---|
| `0x90be` | Loads a byte candidate into `r0`; tests returned `r0` at `0x90c2`. On the true path it restores the candidate to `r0` and tail-branches to `0x9064`, whose raw body reads only `r0`; the residual mask in `r1` is not consumed. |
| `0x17374` | Receives the candidate in `r0`, saves it in `r4`, and tests returned `r0` at `0x17378`. The selected set/clear tail wrappers establish their own `r1` value before dispatch. The input originates from the byte load at `0x17232` in the `0x171fa` path; the source call now forwards that byte. |

The target predicate at `0x17350` leaves its second input in `r1`. At the `0x90be` caller, the following lookup at `0x9064` does not read `r1`; at `0x17374`, the next wrappers overwrite it. Thus the source model returns the consumed boolean in `r0` without misrepresenting the preserved residual as a semantic second return value. `find_highest_eligible_slot` now uses that boolean and calls the `0x9064` lookup with its sole consumed argument.

The existing predicate also has a direct call at `0x95b2`: raw instructions set `r0` from `sl`, load `r1` from `[r9,r4,lsl #2]`, and compare returned `r0` at `0x95b6`. This matches `select_and_apply_key_binding`'s two-argument boolean call and independently confirms that the second argument is a mask word.

## Change and remaining uncertainty

Renamed the existing entry to `test_0x2000735c_mask_bit_or_zero_index`, corrected its boolean return model and both source call paths, and made the existing predicate's shift expression preserve ARM semantics for all low-byte shift counts. No new manifest row was added; the entry was already cataloged, so only the named count changes. The denominator remains provisional: the last raw extent sweep reported 544 gaps and 29 overlaps. No device interaction, firmware build, flash, reset, commit, or push was performed.