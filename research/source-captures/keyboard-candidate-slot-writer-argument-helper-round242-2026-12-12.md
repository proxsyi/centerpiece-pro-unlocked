# Slot-writer argument trace through helper `0x8e28` — Round 242 (2026-12-12)

## Scope and image

This source-only follow-up resolves the `r2` question left open for the direct
call at `0x9aba` in Round 241. Candidate image:
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

A whole-image forced-Thumb disassembly contains one decoded direct `BL 0x8e28`,
at `0x9ab2`. It is a candidate decoded-transfer count, not proof of independent
instruction boundary, reachability, or complete direct/indirect caller coverage.
The site lies in `route_event_by_cached_object_type`, manifest extent
`[0x9aac,0x9b22)`.

## Raw helper path

The helper at `0x8e28` is manifest-owned as a 14-byte `ok` extent
`[0x8e28,0x8e36)`. Its bounded instructions are:

- `0x8e28: ldr r2, [r0, #0]`
- `0x8e2a: ldr r3, [pc, #12]` from literal address `0x8e38`
- `0x8e2c: cmp r2, r3`
- `0x8e2e: ite eq`
- `0x8e30: addeq r0, #8`
- `0x8e32: movne r0, #0`
- `0x8e34: bx lr`

Exact little-endian bytes at `0x8e38` decode to `0x00020c68`. Thus, for a
readable input pointer, the helper returns input `r0 + 8` when the pointed
32-bit word equals `0x20c68`; otherwise it returns zero. In either path, `r2`
retains the loaded pointed word at return. This describes the candidate raw
instructions only; input validity and runtime execution are not established.

## Caller-to-writer argument flow

At `0x9ab0`, the caller saves its incoming `r0` in `r4`, then calls `0x8e28` at
`0x9ab2`. It copies the helper's returned `r0` into `r1` at `0x9ab6`. A zero
result branches around the writer at `0x9aba`; only a nonzero helper result
reaches that `BL 0x998c`.

Consequently, conditional on execution reaching `0x9aba` with a valid readable
input pointer:

- `r0` is the original caller input pointer plus 8;
- `r1` is a copy of that returned `r0`;
- `r2` is the word loaded from the original input pointer, and the nonzero
  return path proves that word equals `0x00020c68`.

This resolves the prior bounded trace's unknown `r2` for this call path. It does
not assign domain meaning to the pointer/word, establish the caller's own
incoming values, prove this path executes, or establish what any writer side
effect means at runtime. Other indirect/computed routes and complete caller or
writer coverage remain open.

## Regression and limits

`tests/test_slot_writer_argument_helper_round242.py` pins the image hash and
size, the literal address/value, every helper instruction in its bounded extent,
the whole-image forced-Thumb direct-`BL` hit at `0x9ab2`, and the contiguous
caller path through `0x9aba`. It is candidate-static characterization, not
runtime or hardware parity evidence.

No source or manifest entry changed. No USB/HID access, reset, write, erase,
flash, or parity operation occurred.
