# Round 82: field-load tail wrapper to the optional-handler helper

Date: 2026-12-06

Static/offline only. Pinned firmware provenance and SHA-256 are recorded in Round 78. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1d0ca`

Added `load_field4_then_tailcall_1cfb0`, span `[0x1d0ca,0x1d0d0)` (6 bytes). Its exact body loads `[r0+4]` into `r0` and unconditionally tail-branches to `0x1cfb0`; `r1/r2` pass through unchanged. The raw caller at `0x1ce84` sets `r0` to `r5` and restores its saved registers before the branch. At that point, the preceding call to `0x132cc` has returned zero; the source retains its residual `r1/r2` as extra outputs when expressing the wrapper call.

The target `0x1cfb0` is independently supported by its own register-save prologue and has other raw callers at `0x13254` and `0x1d0b8`, but remains uncataloged here. The wrapper name therefore describes only its verified field load and branch target; it does not imply target semantics or runtime success.
