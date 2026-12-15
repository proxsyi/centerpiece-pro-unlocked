# Round 298 — the three functions Round 297 called "untraced" are already
# named and decompiled in this repository

**Date:** 2026-12-14 (local)

**Scope:** Correction and synthesis. No new disassembly — this round cross-
references already-committed decompiled source in `src/*.c` (previously
reconstructed and named, status `ok`) against Round 296/297's findings, and
against an independent prior capture from 2026-11-30 that reached the same
conclusions by a different tool. No device interaction, no hardware
probing.

## Correction

Round 297 described `0x10768`, `0x15f56`, and `0x5f70` as "not
independently catalogued by name in this project" / "not traced further
in this round." That was inaccurate: all three already have real,
previously-reconstructed C definitions in this repository's decompiled
source tree, each marked `status: ok`:

- `0x10768` → `read_u32_at_0x200079ec` —
  `src/module_00010000_00011fff.c:648-652`. Six bytes; simply returns
  `*DAT_00010770` (a fixed RAM word at `0x200079ec`).
- `0x15f56` → `schedule_two_events_and_link_masks` —
  `src/module_00014000_00015fff.c:2840-2868`. 170 bytes; computes a
  frequency-to-ticks ratio from `param_5` and the SCT0 config register's
  prescale field (`(*(uint*)(param_1+4) & 0x1fff) >> 5`), calls
  `SCTIMER_CreateAndScheduleEvent` (`0x104c4`) twice with match values
  derived from `param_3`/`param_4`, and on both succeeding writes the
  first event's ID out through `param_6`, then OR-accumulates bits into
  `param_1+param_2*8+0x500`, `+0x504`, and `param_1+0x10`/`+8`. Returns
  `1` on either event-schedule failure, `0` on success.
- `0x5f70` → `configure_sctimer_pwm_edge_event_and_outputs` —
  `src/module_00004000_00005fff.c:1013-1058`. The decompiled source header
  states 292 bytes (`[0x5f70,0x6094)`); `0x6094` is exactly the address of
  the literal `DAT_00006094` the function body itself references three
  times, so the 292-byte figure includes a trailing literal pool and is
  consistent — this also reconciles the 2026-11-30 capture's `250`-byte
  code-only figure for `[0x5f70,0x606a)` (292 total − 250 code ≈ 42 bytes
  of literal pool, not independently re-measured in this round). Takes a
  channel/output index (`param_1`, scaled by `8`), an edge value
  (`param_2`), an output event-ID pointer (`param_3`), and three selector
  args (`param_4`/`param_5`/`param_6`). Reads the global counter via
  `read_u32_at_0x200079ec` and OR-accumulates a `1 << counter`-style bit
  into two fixed registers at `SCT0_BASE_NS + 0x300 + param_1*8` and
  `SCT0_BASE_NS + 0x308 + param_1*8` (`SCT0_BASE_NS = 0x40085000` per the
  identity already established in Round 296/297). It then calls
  `SCTIMER_CreateAndScheduleEvent` again (mask `0x2400`); on success it
  OR-accumulates further bits — selected by `param_4`/`param_5`/`param_6`
  between two fixed-register pairs each (`+0x504`/`+0x500`,
  `+0x534`/`+0x530`, `+0x514`/`+0x510`) — plus `+8`, `+0x14`, `+0x5c`, all
  relative to `SCT0_BASE_NS`. This project's decompiled source does not
  assign names to these numeric SCT0-relative offsets (no vendored SCT
  register-field header exists in this repository, consistent with Round
  297's hedge); they are reported numerically only here as well.

## Cross-check against an independent 2026-11-30 capture

`research/source-captures/keyboard-candidate-kscan-adc-scanner-threshold-event-path-2026-11-30.txt`
(produced earlier, with Apple LLVM `llvm-objdump`, independently of this
round's GNU-objdump-based Round 296/297 work) already described this exact
function body in equivalent terms: base `0x40085000`, two
`SCTIMER_CreateAndScheduleEvent` calls with selectors `0x2400`/`0x2800`, a
call to `0x15f56(base,9,8,2,...)`, eight calls to `0x5f70` with index
values `i+1` through `i+7` then `i`, and seven of the eight followed by
`0x10750` counter updates. This matches Round 297's instruction-level trace
closely and is independent corroboration (different disassembler, earlier
analysis pass, same conclusion) rather than new evidence; the two
passes were not previously cross-linked in `keyboard-firmware/BUILD-LOG.md`
or `REBUILD-ROADMAP.md`.

## Synthesis: does the 8-channel loop match Round 296's 4 physically-pinned channels?

`configure_sctimer_pwm_edge_event_and_outputs`'s `param_1` (the loop
index, `0` through `7` in Round 297's call sequence) directly selects
which 8-byte-stride register pair at `SCT0_BASE_NS+0x300`/`+0x308` is
written. This confirms the 8-iteration loop in Round 297 configures edge
events for **all eight** `SCT0_OUTn` channels (`n=0..7`), not only the
four channels Round 296 found physically routed to MCU package pins
(`SCT0_OUT0`, `SCT0_OUT2`, `SCT0_OUT5`, `SCT0_OUT6` → pins 1, 90, 60, 91).

This leaves open, and does **not** establish, why four internal channels
are configured here with no corresponding pin-mux call found so far
(`SCT0_OUT1`, `OUT3`, `OUT4`, `OUT7`): possibilities include internal-only
use (feeding another on-chip peripheral rather than a package pin),
reservation/future use, or a pin-mux call this project has not yet traced.
No claim is made about which possibility is correct.

## What this round does and does not establish

**Establishes:** the three previously-flagged "untraced" callees are
already named and decompiled in this repository, with specific file/line
citations; their bodies are consistent with, and extend, Round 297's
instruction-level trace; an earlier, independent 2026-11-30 capture reached
compatible conclusions by a different method; and the 8-channel loop
configures all eight internal `SCT0_OUTn` channels, only half of which
Round 296 found pinned to physical package pins.

**Does not establish:** the purpose or destination of the four
non-physically-pinned channels; the semantics of any numeric SCT0-relative
offset (still not named, no vendored header found); any runtime,
board-level wiring, or hardware-parity fact.

## Pinned method and limits

This round is source-citation and cross-reference only; no new
disassembly of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` was performed.
Candidate identity (unchanged from Rounds 296/297):
length **153,296 bytes**, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Regression

Added `tests/test_kscan_adc_helpers_cross_reference_round298.py` with
tests that: read the three cited `src/*.c` files and assert the named
functions, their addresses, and their key behavioral claims (constants
`0x200079ec`/`0x40085300`/`0x40085308`/`0x2400`, the `param_1*8` scaling,
the `read_u32_at_0x200079ec` internal calls) are present verbatim; assert
the 2026-11-30 capture file exists and states the matching facts; and
assert this round's capture states its hedges (does not establish the
non-pinned channels' purpose, does not assert named SCT register fields).

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_kscan_adc_helpers_cross_reference_round298.py' -v
```

## Remaining work

Trace any additional pin-mux calls elsewhere in the candidate that might
route `SCT0_OUT1`/`OUT3`/`OUT4`/`OUT7` to other package pins or confirm
they are internal-only; reconcile the `292`-byte vs `250`-byte size
figures for `0x5f70`; look for a vendored or public SCT0 register-field
reference to name the numeric offsets found in Rounds 297-298; continue
the Round 292 configuration-template writer/reader census and the Round
295 untraced-callee trace. No device write, flash, or physical probing
occurred or is implied by this round.
