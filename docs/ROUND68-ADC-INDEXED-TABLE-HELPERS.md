# Round 68: verified ADC sampling and indexed table outputs

Date: 2026-12-06

Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.

## Changes

Named two previously unnamed functions and updated every source reference plus the corresponding `MANIFEST.csv` rows:

- `0x00002ee4`, 232 bytes — `read_nine_scaled_lpadc_samples`.
- `0x0000347c`, 78 bytes — `populate_two_indexed_u16_outputs_for_72_records`.

## Evidence

### `0x00002ee4`

The exact Thumb range is `[0x2ee4, 0x2fcc)`. It configures LPADC command 1, waits for the controller status bit tested by the raw loop to clear, writes command/trigger configuration, starts the conversion path, waits on the semaphore, then loads nine halfwords at byte offsets `0, 4, 8, 12, 16, 24, 28, 32, 36`. Each value is multiplied by `0xCE4` and arithmetic-shifted right by 15 into nine consecutive output words. It returns zero.

Raw caller setup is consistent with the source's two-register ABI `(conversion-context, output-array)`: call sites at `0x2ffc` and `0x3082` load the context into `r0` and a stack-local output array address into `r1`; sites at `0x360a` and `0x3638` pass a preserved context in `r0` and local output pointer in `r1`. The routines consume the output array only after the call. The scaling's physical unit and the interpretation of the caller's context are not inferred.

### `0x0000347c`

The exact Thumb range is `[0x347c, 0x34ca)`. It loops 72 times. For each iteration it reads a selector byte from a global record array at index `4*i`, clamps values below 2 to 2, derives two selector-relative indices, reads two `u16` values from a global table using a record stride of `0x28` halfwords, and stores those values into two global output arrays at index `4*i`. It has no explicit parameters and returns normally.

Raw call sites `0x3e4c`, `0x522a`, and `0x6f34` call it without preparing arguments, consistent with the no-argument ABI. The next manifest function begins at `0x34d8`; no overlap is indicated. The values' domain meanings remain unknown, so the name describes only observed mechanics.

## Validation boundary

This round independently checked the raw candidate bodies and representative/all observed direct call instructions against the existing source and manifest entries. It does not establish that the catalog is a complete raw-function census or that the ADC scaling corresponds to a particular physical quantity. Project totals and repository checks are recorded after regeneration in the current progress artifacts.
