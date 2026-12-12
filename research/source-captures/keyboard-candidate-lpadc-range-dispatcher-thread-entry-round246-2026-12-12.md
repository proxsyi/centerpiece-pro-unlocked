# Round 246 — candidate LPADC initializer path through thread setup

**Evidence class:** candidate-static raw-image reconstruction. This round connects a literal-backed candidate thread-entry value to calls of the callback-range dispatcher. It does not establish that the thread is created, scheduled, or executed on hardware.

## Pinned image and bounded sites

Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

A whole-image forced-Thumb `objdump` pass reproduces five decoded `BL` lines to `invoke_callback_range_and_clamp_status_byte` at `0x139a4`: `0x13a12`, `0x13a1c`, `0x13ad6`, `0x13b36`, and `0x13b3e`. The last three are inside the cataloged `z_cstart` extent `[0x13ad0,0x13ba2)` and are preceded by `r0=0`, `r0=1`, and `r0=2`. These are decoded candidate calls, not proof that startup executes.

## Candidate thread-entry pointer

`z_cstart` loads `r7` at `0x13afa` from literal address `0x13b94`; the exact little-endian word there is Thumb value `0x13a09`, the candidate code address `0x13a08` with bit 0 set. A whole-image byte-offset scan finds this exact word only at `0x13b94`. At `0x13b5a`, `z_cstart` copies it to `r3` and calls `z_setup_new_thread` at `0x13c48`. The bounded setup helper saves incoming `r3` in `r8` (`0x13c4c`) and forwards it back in `r3` at `0x13ca2` to helper `0x0c09c` (`BL` at `0x13ca6`). Later, `z_cstart` passes the preserved pointer in `r2` to `arm_thread_context_switch_trampoline` at `0xc128` (`BL` at `0x13b82`). The trampoline moves `r2` to `r0` and calls `z_thread_entry` at `0x9ef0`; that entry saves the pointer in `r5` and reaches `BLX r5` at `0x9f14` after two bounded helpers whose exact bodies do not write `r5`. Thus the candidate pointer reaches an indirect thread-entry call in the static flow. This is not evidence that startup or the thread executes on hardware.

## Index 3 range and registry pair

The bounded dispatcher at `[0x139a4,0x13a04)` indexes adjacent bounds in table `0x226bc`. The pinned first six words are `(0x1dfd0, 0x1dfd0, 0x1e038, 0x1e040, 0x1e1b0, 0x1e1e8)`. The decoded call at `0x13a12` is preceded by `r0=3`; for that index the half-open callback range is `[0x1e040,0x1e1b0)`. It contains candidate pair `[0x1e158,0x1e160)`, whose words are `(0x1892f, 0x1e590)`. The next call at `0x13a1c` is preceded by `r0=4`, selecting `[0x1e1b0,0x1e1e8)`.

Combined with Round 232's bounded dispatcher argument trace, if candidate code at `0x13a08` executes and reaches its index-3 call, the dispatcher selects callback entry `0x1892e` and passes candidate row `0x1e590` in `r0`. That row's `+0x10` word is `0x200002e0`, which Round 245 showed is disjoint from the known LPADC records when used as parser base. This does **not** establish that parser `0x1889e` or consumer `0x18a04` runs; those are separate operation-table paths.

## Boundary and reachability caveat

The two `0x13a12`/`0x13a1c` call decodings lie numerically inside the current manifest extent `[0x13974,0x13a62)` for the entry at `0x13974`. But that entry's bounded raw path ends at unconditional `B.W 0xbee0` at `0x1399c`; its PC-relative word at `0x139a0` is `0x20007d10`. The later calls are therefore not reachable from that entry path. At the Round 246 checkpoint, candidate entry `0x13a08` had no separate manifest row; no decoded `BL` or unconditional `B` transfer to its untagged address was found. Its exact Thumb-tagged reference and setup-helper argument flow supported an independent entry, but the local instruction/pool extent had not yet been bounded. Round 247 supersedes that extent caveat with exact instruction bytes `[0x13a08,0x13a34)` and referenced literal words at `0x13a34`/`0x13a38`, while leaving source/manifest reconciliation and the oversized `0x13974` entry unresolved. No source or manifest row was changed in either round.

**Later correction (Round 249):** the historical `[0x13974,0x13a62)` manifest span is superseded by a 48-byte candidate raw span `[0x13974,0x139a4)`. The two dispatcher decodings are now outside that corrected span and remain after the entry's `B.W 0xbee0` at `0x1399c`; they are not attributed to `0x13974`. See `keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md` and `tests/test_fatal_halt_entry_extent_round249.py`. The corrected bound does not prove runtime execution or complete symbol ownership.

## Regression and remaining work

`tests/test_lpadc_range_dispatcher_thread_entry_round246.py` pins the image hash, direct-call census, caller indices, table bounds, registry pair, exact thread-entry pointer word and its bounded setup-helper register flow. Focused test: **1 passed**. Full-suite and documentation gates are recorded in `keyboard-firmware/BUILD-LOG.md` after the round is complete.

**Next offline step (after Round 249):** the local instruction/pool bounds are
pinned, but source-level call ABI and behavior for candidate entry `0x13a08`
remain unreconciled. Trace its callee argument/return use before adding a
source/manifest row. Round 249 supersedes the pending `0x13974` raw-body/extent
correction with candidate interval `[0x13974,0x139a4)` (48 bytes); see
`keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md`. Continue
the LPADC writer/caller audit afterward. Runtime execution and complete symbol
ownership remain unverified.

No USB/HID access, reset, device write, erase, flash, or parity operation occurred. No staging, commit, or push; the mixed worktree remains preserved.