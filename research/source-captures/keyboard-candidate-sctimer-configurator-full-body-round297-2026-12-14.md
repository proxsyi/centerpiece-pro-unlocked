# Round 297 — full body trace of `configure_sctimer_channels_for_kscan_adc`

**Date:** 2026-12-14 (local)

**Scope:** Candidate-static instruction trace of the remainder of an
already-cataloged 632-byte function (`[0x6154,0x63cc)`). Round 296 traced
its call to the pin-mux helper (`0x6098`); this round traces everything
else in the body, using base-address identities already independently
established and cited in prior rounds (`SCT0_BASE_NS=0x40085000` per
`keyboard-firmware/BUILD-LOG.md:1150,3459`; `INPUTMUX_NS=0x40006000` per
many prior rounds, e.g. `keyboard-firmware/BUILD-LOG.md:1263-2590`). No
device interaction, physical probing, or any non-public documentation was
used.

## Register trace

Raw disassembly of `[0x6154,0x63a4)` (objdump, forced-Thumb,
`--adjust-vma=0`; literal pool at `[0x63a4,0x63cc)` read as raw
little-endian words, not instructions):

- `r4` is loaded once, early (`0x6186`), from the literal pool word at
  `0x63a8` = `0x40085000` — the already-confirmed `SCT0_BASE_NS`. `r4` is
  held as the SCT0 base for the rest of the function.
- `0x618a`: `bl 0x1ac36` (catalogued `SCTIMER_GetDefaultConfig`), `0x6192`:
  `bl 0x10408` (catalogued `SCTIMER_Init`), both already named in Round
  163. `0x6196`-`0x6198`: `r0 = [pc]@0x63ac = 0x40006000` (`INPUTMUX_NS`),
  `bl 0x1abf8`.
- `0x619c`-`0x61ac`: two calls to the already-catalogued indexed helper at
  `0x1ac06` (per `keyboard-firmware/BUILD-LOG.md:1298,1505`, this helper
  writes to `INPUTMUX_NS`-based indexed registers), reloading
  `r0 = 0x40006000` each time: first with `r1=1, r2=16`, second with
  `r1=2, r2=13`. No further argument semantics (e.g. which physical
  trigger/input selector `16`/`13` names) are traced in this round.
- `0x61b0`-`0x61b2`: `r0=r4` (`SCT0_BASE_NS`), `bl 0x10768`; result moved
  into `r7` (`0x61be`). `0x10768` is not independently catalogued by name
  in this project yet; it is only identified by address here.
- `0x61c0`-`0x61d2`: first call to the already-catalogued, twice-called
  `SCTIMER_CreateAndScheduleEvent` (`0x104c4`, per Round 163) with
  `r0=r4`, `r1=0x2400`, `r2=0`, `r3=1`, plus two stack words `sp[0]=0`,
  `sp[4]=` literal `0x63c4` = `0x200063ec`. `cbz r0,0x61e0` — a non-zero
  (error) result falls through into the shared failure path.
- `0x61d4`-`0x61dc` (failure path): `r6 = 0xFFFFFFFF`; `r0=r6`; function
  epilogue returns. This is the function's only error return, reached if
  either `SCTIMER_CreateAndScheduleEvent` call fails.
- `0x61e0`-`0x61f8`: second `SCTIMER_CreateAndScheduleEvent` call, with
  `r1=0x2800`, `r3=1`, stack words `sp[0]=r0` (the first call's return
  value, by then known to be `0`), `sp[4]=` literal `0x63c8` =
  `0x200063e8`. `r6` is set to this call's return value (`0` on success).
  `bne.n 0x61d4` — non-zero branches to the same failure path.
- `0x61fa`-`0x6208`: on the joint success path, `r5=1` is established as a
  constant (reused throughout as a bit/index value of `1`, with `r6`
  holding `0` from the prior step), then `bl 0x15f56` is called with
  `r0=r4`, `r1=9`, `r2=8`, `r3=2` and two stack words
  (`sp[0]=r5`, `sp[4]=sp+8`'s address). `0x15f56` is not independently
  catalogued by name in this project yet.
- `0x620e`-`0x6230`: reads a word through `sl` (loaded earlier, `0x61b8`,
  from literal `0x63c4` = `0x200063ec`) and a value derived from
  `[r4,#1284]`/`0x504`; shifts `r5` (`1`) left by that value and
  OR-accumulates the result into three SCT0-base-relative registers at
  offsets `0x504`, `0x534`, `0x514` (read-modify-write, `ldr`/`orrs`/`str`
  each).
- `0x6234`-`0x6256`: the same pattern repeats using a second shift amount
  read through `r9` (loaded earlier, `0x61e0`, from literal `0x63c8` =
  `0x200063e8`), again OR-accumulated into offsets `0x504`, `0x534`,
  `0x514`.
- `0x625a`-`0x628a`: both shifted values (the `sl`-derived one truncated to
  16 bits via `uxth`, and the `r9`-derived one likewise) are OR-accumulated
  into four more SCT0-base-relative offsets: `0x528` (twice, once per
  value), `0x008`, and `0x014`.
- `0x628c`-`0x6338`: an 8-iteration sequence. A base pointer `r8` is taken
  from `sp+8` (the earlier `0x15f56` call's output location). `r1` is set
  once just before the loop (`0x6280`, `r1 = r7 + 1`, using the `r5=1`
  constant), then for the remaining seven iterations to
  `r7+2, r7+3, r7+4, r7+5, r7+6, r7+7`, and finally `r7+0` (plain `r7`) —
  i.e. offsets `1` through `7` then `0`, in that order. Each iteration
  calls `bl 0x5f70` with `r0=r8`, that index as `r1`, a rotating
  stack-slot address as `r2`, and an alternating `0`/`1` value (`r5`/`r6`)
  as `r3`; the first seven iterations are each immediately followed by
  `bl 0x10750` with `r0=r4` (`SCT0_BASE_NS`). The eighth iteration omits
  the follow-up call. Neither `0x5f70`, `0x10750`, nor `0x15f56`'s output
  structure at `sp+8` is traced further in this round; `r7`'s own origin
  (`0x10768`'s return value) is likewise untraced.
- `0x6338`-`0x6352`: the final loop iteration's stack value (`sp+40`) is
  shifted left by `r5` (`1`), masked to 16 bits, and used in a
  **bit-clear** (`bic.w`, not OR) against SCT0-base-relative offset
  `0x014`, then a separate shift/OR writes into offset `0xf0`.
- `0x6356`-`0x635e`: one more OR-accumulate into offset `0x52c`.
- `0x6362`-`0x637e`: two indexed table lookups. Each reads a word through
  `sl`/`r9` respectively, adds `96` (`0x60`), and uses that as a
  `lsl #3`-scaled index into a table based at `r4` (`SCT0_BASE_NS`),
  storing the looked-up word into two **fixed RAM destinations**: literal
  `0x63b0` = `0x200063e4` and literal `0x63b4` = `0x200063e0`.
- `0x6380`-`0x6386`: loads two more literals — `0x63b8` = `0x1e5c0` and
  `0x63bc` = `0x5f35` — and calls the already-catalogued generic-writer
  wrapper at `0x18024` (per `docs/KNOWN-UNKNOWNS.md:57`, this wrapper
  reorders handler/argument inputs before calling a generic two-word-slot
  writer at `0xbb50`). This is the **second** known direct caller of
  `0x18024` in this project's evidence (the first, per `KNOWN-UNKNOWNS.md`,
  is `0x6386` inside `configure_sctimer_channels_for_kscan_adc` itself —
  i.e. this exact call site; no new caller is discovered, this round only
  confirms the call's immediate argument literals: `0x1e5c0`, `0x5f35`).
- `0x638a`-`0x639e`: three final fixed-value writes — `0x1000` into a
  pointer held in `fp` (loaded at `0x6176` from literal `0x63c0` =
  `0xe000e100`, an ARMv8-M NVIC-range address, not traced further this
  round); bit 2 cleared at `[r4+4]` (`SCT0_BASE_NS+4`); and `0xFFFFFFFF`
  stored at `[r4+244]` (`SCT0_BASE_NS+0xf4`).
- `0x63a2`: unconditional branch back to `0x61d8` — the shared return,
  which returns whatever is currently in `r6`. On the traced success path
  `r6` was last set to `0` (the second `SCTIMER_CreateAndScheduleEvent`
  call's success return), so the function returns `0` on success and
  `0xFFFFFFFF` on either `SCTIMER_CreateAndScheduleEvent` failure.

## What this establishes, and what it does not

**Establishes:** the function's complete control flow (two possible early
failure exits, one success exit); that two `INPUTMUX_NS`-based indexed
writes (via already-catalogued helper `0x1ac06`) happen between
`SCTIMER_Init` and the two `SCTIMER_CreateAndScheduleEvent` calls; that an
8-iteration indexed loop over values derived from `r7` (base `0x10768`'s
return) configures SCT0-base-relative registers at offsets `0x504`,
`0x514`, `0x528`, `0x52c`, `0x534`, `0x008`, `0x014`, `0xf0`, `0xf4`, and
`0x004` via read-modify-write OR/AND-clear operations; and that the
function's own argument literals to the known generic-writer wrapper
(`0x18024`) at this specific call site are `0x1e5c0` and `0x5f35`.

**Does not establish:** the semantic meaning of any SCT0-base-relative
offset in this round (no vendored SCT register-field header was found in
this repository, unlike the IOCON header Round 296 used — offsets are
reported numerically only, not asserted as named SCT registers); the
bodies of `0x1ac06`'s argument semantics (`index=1/2`, `value=16/13`),
`0x10768`, `0x15f56`, `0x5f70`, `0x10750`, or the generic-writer target
`0xbb50`'s effect from this call's specific arguments; which of the two
`SCTIMER_CreateAndScheduleEvent` event masks (`0x2400`/`0x2800`)
corresponds to which of the four physically pinned-out channels from
Round 296, or whether all 8 loop iterations correspond 1:1 to the 8
possible `SCT0_OUTn` channels; any runtime/execution fact, board-level
wiring, or hardware parity.

## Pinned method and limits

Candidate length: **153,296 bytes**. Candidate SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
(unchanged from Round 296). Disassembler: GNU objdump 2.47.20260726,
forced-Thumb, `--adjust-vma=0`, bounded `[0x6154,0x63a4)` plus the literal
pool `[0x63a4,0x63cc)` read as raw words.

## Regression

Added `tests/test_sctimer_configurator_full_body_round297.py` with
image-pinned characterization tests for: candidate identity; the two
`INPUTMUX_NS` indexed-helper calls and their immediate arguments; the two
`SCTIMER_CreateAndScheduleEvent` calls, their masks, and the shared
failure/success return; the eight-iteration loop's index pattern and call
targets; the two fixed-RAM-destination table-lookup stores; the
generic-writer call's argument literals; and the capture's hedging (must
state SCT0 offsets are not named/confirmed register fields and that no
runtime/board fact is established).

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_sctimer_configurator_full_body_round297.py' -v
```

## Remaining work

If a vendored or public SCT0 register-field reference becomes available,
re-visit the numeric SCT0-base-relative offsets (`0x504`, `0x514`, `0x528`,
`0x52c`, `0x534`, `0x008`, `0x014`, `0xf0`, `0xf4`, `0x004`) to name them
confidently. Trace `0x10768`, `0x15f56`, `0x5f70`, and `0x10750` to learn
what the 8-iteration loop configures per index, and whether that maps
1:1 onto the four physically pinned-out `SCT0_OUTn` channels identified in
Round 296. No device write, flash, or physical probing occurred or is
implied by this round.
