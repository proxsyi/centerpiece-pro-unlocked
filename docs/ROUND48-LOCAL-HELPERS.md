# Round 48: indexed word-pair and priority-byte helpers

**Date:** 2026-12-05  
**Scope:** Offline static analysis of the pinned firmware image. No device
interaction, firmware build, flash, reset, commit, or push.

## Result

Four additional local behavior names were applied after checking the raw Thumb
bodies, their exact boundaries, source references, and direct call instructions.
Coverage is **521/917 (56.82%)**; **396** functions remain unnamed. This is
interim progress, not the requested 100% endpoint.

Firmware SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x0000bb50` — `store_word_pair_at_index_stride_8`: loads the table base from
the literal at `0xbb60`, stores `r2` at `base + 8*r0`, then stores `r1` at
`base + 8*r0 + 4`. The raw body is 14 bytes and matches the local pseudocode.
Its only raw direct caller is `0x1802e`; no record or table semantics are
assigned.
- `0x0000bffc` — `write_irq_priority_byte_by_signed_index`: the 34-byte raw body
uses `r0` as a signed selector and writes the low byte of `r1 << 5`. For
nonnegative selectors the address is `0xe000e400 + r0`; for negative selectors
it uses the literal `0xe000ed14 + (r0 & 0x0f)` (the literal at `0xc020` was
read back from the pinned image). Raw entries are `0x18018` (tail branch from
`0x18014`) and `0x18036` (call from `0x18024`). The prior pseudocode declared
four arguments and used a stale `param_4`; the raw body consumes only `r0` and
`r1`. The recovered definition was corrected to two inputs. This is a local
behavior label, not an exact CMSIS, vendor, or RTOS attribution.
- `0x00018014` — `write_irq_priority_from_value_plus_one_by_signed_index`: the
8-byte body adds one to `r1`, sign-extends the low byte of `r0`, and tail-branches
to `0x0bffc`. Full-image disassembly found 14 direct callers: `0x0d078`,
`0x0d088`, `0x0d098`, `0x0d0a8`, `0x0d0b8`, `0x0d0c8`, `0x0d0d8`, `0x0d0e8`,
`0x0d46e`, `0x18920`, `0x18dc0`, `0x1986e`, `0x19884`, and `0x1989a`. The
`0x0d46e` caller maps to `usb_dc_attach`; its source call supplies `0x2f` and
`2`, then enables IRQ `0x2f`. The source pseudocode had a third zero argument;
raw code and the complete target body show that `r2` is not consumed, so the
stale expression was removed. The other 13 call sites fall in gaps in the
current manifest; their source-level caller identities remain unresolved.
- `0x00018024` —
`store_word_pair_and_write_irq_priority_from_value_plus_one`: the 26-byte body
saves the original index/value, calls `0x0bb50` with `r0=index`, `r1=original
r2`, and `r2=original r3`, then calls `0x0bffc` with the sign-extended low
byte of the index and the original second argument plus one. It restores and
returns the original index. The sole raw caller is `0x6386`; it sets `r0=12`,
loads `r2` and `r3` from literals, and writes `r6` as a fifth stack argument.
The source caller at `module_0000e000_0000ffff.c:433` reports a zero in `r1`,
whereas raw instructions pass `r6`; the value provenance for `r6` is unresolved
and no particular priority value is claimed. The function signature now records
the fifth, unused stack argument. Its decompiled call to `0x0bb50` was reduced
from five apparent arguments to the three registers actually set by the raw
instructions. The word-pair table's meaning remains unknown.

## Deferred items

- Historical Round 48 checkpoint: `0x0001800c` was still unnamed. Round 70
  named its local forwarding behavior; Round 249 further reconciled its target
  and caller models. It loads the first word from the incoming pointer and
  tail-forwards that value and pointer to candidate entry `0x13974`; the SVC
  wrapper preserves/restores its incoming `r0`. The target's candidate-static
  behavior and limits are recorded in the Round 249 capture. This does not prove
  runtime invocation or complete symbol ownership.
- Raw call-site-to-source mapping remains incomplete for the 13 unmapped direct
calls to `0x18014`; the label is limited to the verified local operation.

## Verification and boundaries

Progress regenerated at **521/917 (56.82%)**. Unit tests passed (1/1),
`git diff --check` passed, and no renamed `FUN_` tokens remain for the four
addresses in `src/`. Normal-mode live-confirmed commands remain 15/38,
backup/hash-verified flash remains 259,584/262,144 bytes, and write-class
hardware tests remain 0/10. No device interaction, firmware build, flash,
reset, commit, or push.
