# Candidate indexed BLX and callback-table initialization — Round 236 (2026-12-12)

## Scope and pinned input

Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

This follow-up reconciles two independent read-only audits made in the isolated
Round 223 scratch directory. They reproduced 226 whole-image forced-Thumb
`BLX` decodings. Operand counts are `r3=162`, `r5=20`, `r4=11`, `r6=11`,
`r7=8`, `r9=4`, `r8=3`, `r2=3`, `sl=2`, `fp=1`, and `sp=1`. The first audit's
numbered-register grouping accounted for 222 sites; the remaining four alias
operands are `sl` (2), `fp` (1), and `sp` (1), reconciling to 226. These remain
candidate decodings, not validated instruction boundaries, reachable calls, or
runtime invocations. Neither audit completed a per-site target-provenance or
callback-writer census.

## Indexed indirect-call path

Forced-Thumb disassembly at candidate offset `0x103f0` gives bytes `98 47`
(`BLX r3`). The bounded local sequence at `0x103d0` is:

| Address | Bytes | Candidate decode |
|---|---|---|
| `0x103d6` | `00 26` | `movs r6,#0` |
| `0x103e0` | `df f8 20 80` | `ldr.w r8,[pc,#32]` → literal at `0x10404` |
| `0x103ea` | `58 f8 26 30` | `ldr.w r3,[r8,r6,lsl #2]` |
| `0x103ee` | `03 b1` | `cbz r3,0x103f2` |
| `0x103f0` | `98 47` | `blx r3` |
| `0x103f2`–`0x103fa` | — | shifts the event word, increments `r6`, compares with 16, and loops |

The literal word at `0x10404` is bytes `f4 79 00 20`, value
`0x200079f4`. A second exact occurrence of that word is at `0x104b4`; it is
loaded by `SCTIMER_Init` at `0x1048c`. Whole-image byte scanning found only
those two occurrences. Conditional on the local instruction sequence being a
valid executed path, the target equation is
`r3 = *(uint32_t *)(0x200079f4 + 4*r6)`; the call is skipped for a zero word.
The local counter starts at zero and the loop's compare/branch bounds it to
indices 0–15, a 16-word/64-byte candidate table at
`[0x200079f4,0x20007a34)`.

Important boundary: `0x103f0` is in a gap in the current `MANIFEST.csv`; the
surrounding forced-Thumb prologue/loop/epilogue is not thereby a confirmed
function extent. This is candidate-static target provenance only.

## Candidate initializer evidence

`SCTIMER_Init` is cataloged at `0x10408` with extent `[0x10408,0x104a2)`.
Its bounded sequence sets `r4=0`, sets `r2=64`, copies `r4` to `r1`, loads
`r0=0x200079f4` from literal `0x104b4`, and calls byte-fill helper `0x1ded6`
at `0x10494`. The helper's bounded loop stores `r1` byte-by-byte through the
range `[r0,r0+r2)`. Thus, if this initializer executes, it clears the 64-byte
candidate table before any later writer; this does not prove initializer
execution or later table contents.

Both audits also searched every byte offset for exact little-endian words for
`0x1abf8`, `0x1abf9`, `0x1ac06`, `0x1ac07`, `0x1ac14`, and `0x1ac15`; none was
found. This excludes those exact stored forms in the image, not values written
to the SRAM table later, split/computed pointers, or indirect routes. No writer
that installs nonzero entries into this 16-word table was established. The
indexed `BLX` therefore remains a live static lead for those helper targets,
not a proven route and not a negative exclusion.

## Verification and limits

- New regression: `tests/test_blx_indexed_dispatch_round236.py` pins the candidate hash, exact call bytes, literal occurrences, indexed-load/loop sequence, manifest gap, initializer arguments, and byte-fill loop.
- Focused Round 236 test: **1 passed**; combined Round 223/225/236 tests: **6 passed**.
- Full serial `python3 -m unittest discover -s tests`: **365 passed, 0 failed**.
- No Rust source/build input changed; Rust tests, clippy, and Cortex-M33 build were not rerun.
- No complete register-provenance audit of all 226 `BLX` sites, nonzero table-writer census, function-boundary validation for `0x103d0`, reachability, runtime values, or physical behavior is established.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no staging, commit, or push.

Next offline: find and bound all candidate writers/registrations to
`[0x200079f4,0x20007a34)`, trace candidate callers/entry conditions for
`0x103d0`, and continue the indirect-target census without inferring runtime
execution. Keep INPUTMUX request routing, board pin/channel mapping, and device
parity unresolved.

## 2026-12-12 census clarification (Round 243)

The earlier whole-image count of 226 forced-Thumb disassembler `BLX` lines is
reproduced. A separate halfword-aligned raw signature scan yields 256 because
30 matching halfwords are embedded as the second halves of 32-bit Thumb
instructions. This distinction does not validate the remaining instruction
boundaries or complete target provenance. See
`research/source-captures/keyboard-candidate-blx-raw-signature-boundary-reconciliation-round243-2026-12-12.md`
and `tests/test_blx_raw_signature_boundary_reconciliation_round243.py`.