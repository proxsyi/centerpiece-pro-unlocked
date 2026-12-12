# Candidate direct callers of the `0x20007360` slot writer — Round 241 (2026-12-12)

## Scope and image

This offline follow-up traces direct callers of the Round 240 slot-writing
function at `0x998c`. Candidate image is
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

A whole-image forced-Thumb listing contains two `BL` decodings to `0x998c`, at
`0x9a20` and `0x9aba`. Both sites lie in exactly one manifest extent, and their
bounded instruction paths are checked below. The same listing has no decoded
unconditional `B`/`B.N`/`B.W` transfer to `0x998c`. An unaligned byte scan finds
no exact little-endian words `0x0000998c` or `0x0000998d`. These are bounded
encoding/word screens only; they do not exclude indirect, computed, split, or
runtime-built targets and do not constitute a complete caller census.

## Caller at `0x9a20`

The site is in `scan_8byte_key_table_and_update_12byte_rows`, manifest extent
`[0x99f4,0x9a80)`. Its initial raw state is `r0=0`, `r1=0x2562c`, `r2=0`,
`r7=r1`, and `r6=0x256b4`. The exact literal pools are pinned by the regression.

The bounded loop advances `r1` by 8 and increments `r0` on its accepted-row
path. It scans a second candidate address interval
`[0x200018dc,0x20001900)` by 12-byte steps; on that path `r2` is set from `r3`
when a row is selected. When the outer `r1` loop ends, `r2==0` branches directly
to the call with the accumulated `r0`, terminal `r1`, and zero `r2`. If `r2` is
nonzero, the path loads `r3=0x256bb` and `r1=0x25625`, computes a halfword value
from `(0x256bb-0x2562c)>>3`, subtracts one, and stores it at `[r2+6]` before
calling. In either branch the code reaches `BL 0x998c`; the exact live values
remain data-dependent on the preceding scan. No domain meaning is assigned to
the arrays, row, count, or halfword.

## Caller at `0x9aba`

The site is in `route_event_by_cached_object_type`, extent `[0x9aac,0x9b22)`.
The function saves incoming `r0` in `r4`, calls `0x8e28` at `0x9ab2`, copies
the returned `r0` to `r1`, and tests `r0`. A zero result skips the `0x998c`
call; a nonzero result reaches `BL 0x998c` with `r0` equal to that returned
value and `r1` copied from it. No `r2` setup is present between that helper
return and the call, so its call-site value is unresolved/clobberable and is
not reconstructed from source pseudocode. The raw trace does not assign a
meaning to `0x8e28`'s result or establish that this path executes.

## Regression and limits

`tests/test_blx_fp_slot_callers_round241.py` pins the candidate hash, the two
forced-Thumb direct `BL` sites and their unique manifest owners, the absence of
decoded direct unconditional transfers and exact stored target words, the
literal-backed bounds, and both caller control-flow/register paths. This is a
candidate-static direct-transfer trace, not proof of runtime reachability or a
complete direct/indirect caller census.

No source pseudocode, Rust behavior, or manifest entry changed. No USB/HID
access, device reset, write, erase, flash, or parity operation occurred. The
Round 240 slot writer's complete writer set, the second caller's unresolved
`r2`, runtime object/callback values, hardware parity, actual CPro USB
configuration descriptors, physical scan map, and remaining reconstruction
milestones remain open.
